// Copyright 2020-2026 The Defold Foundation
// Copyright 2014-2020 King
// Copyright 2009-2014 Ragnar Svensson, Christian Murray
// Licensed under the Defold License version 1.0 (the "License"); you may not use
// this file except in compliance with the License.
//
// You may obtain a copy of the License, together with FAQs at
// https://www.defold.com/license
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.

#include "platform_vita_perf.h"

#if defined(__vita__) || defined(DM_PLATFORM_VITA)

#include <dmsdk/dlib/log.h>
#include <dmsdk/dlib/time.h>
#include <dmsdk/dlib/configfile.h>
#include <dmsdk/dlib/dstrings.h>

#include <psp2/kernel/sysmem.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <pthread.h>
#include <malloc.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if !defined(DM_PLATFORM_VITA_HEADLESS)
#include <vitaGL.h>
#endif

namespace dmVitaPerf
{
    static const uint32_t SAMPLE_CAPACITY = 2048;
    static const uint32_t PERF_LOG_LIMIT = 512 * 1024;

    static bool     g_Enabled = false;
    static uint32_t g_IntervalUs = 5 * 1000 * 1000;
    static uint32_t g_TargetFps = 60;
    static uint64_t g_StartUs = 0;
    static uint64_t g_PrevUs = 0;
    static uint32_t g_Samples[SAMPLE_CAPACITY];
    static uint32_t g_Sorted[SAMPLE_CAPACITY];
    static uint32_t g_SampleCount = 0;
    static uint32_t g_FrameDrawCalls = 0;
    static uint64_t g_DrawSum = 0;
    static uint32_t g_DrawMax = 0;
    static uint32_t g_WarmupRemaining = 0;
    static bool     g_FirstFrame = true;
    static FILE*    g_PerfFile = 0;

    // Log lines are queued to a writer thread so a slow filesystem flush cannot
    // add a dropped frame to the run being measured.
    static const uint32_t LOG_LINE_CAPACITY = 128;
    static const uint32_t LOG_LINE_SIZE = 512;
    static char g_LogLines[LOG_LINE_CAPACITY][LOG_LINE_SIZE];
    static uint32_t g_LogHead = 0;
    static uint32_t g_LogTail = 0;
    static uint32_t g_LogDropped = 0;
    static pthread_mutex_t g_LogMutex = PTHREAD_MUTEX_INITIALIZER;
    static pthread_cond_t g_LogCond = PTHREAD_COND_INITIALIZER;
    static pthread_t g_LogThread;
    static bool g_LogThreadRunning = false;
    static bool g_UseLogThread = false;

    static int CompareU32(const void* a, const void* b)
    {
        uint32_t va = *(const uint32_t*) a;
        uint32_t vb = *(const uint32_t*) b;
        return va < vb ? -1 : (va > vb ? 1 : 0);
    }

    static void* PerfLogThread(void*)
    {
        while (true)
        {
            char line[LOG_LINE_SIZE];

            pthread_mutex_lock(&g_LogMutex);
            while (g_LogHead == g_LogTail && g_LogThreadRunning)
                pthread_cond_wait(&g_LogCond, &g_LogMutex);

            if (g_LogHead == g_LogTail && !g_LogThreadRunning)
            {
                pthread_mutex_unlock(&g_LogMutex);
                break;
            }

            dmStrlCpy(line, g_LogLines[g_LogTail], sizeof(line));
            g_LogTail = (g_LogTail + 1) % LOG_LINE_CAPACITY;
            pthread_mutex_unlock(&g_LogMutex);

            if (g_PerfFile)
            {
                fputs(line, g_PerfFile);
                fputc('\n', g_PerfFile);
                fflush(g_PerfFile);
            }
        }
        return 0;
    }

    static void PerfQueueLine(const char* line)
    {
        if (!g_UseLogThread)
        {
            if (g_PerfFile)
            {
                fputs(line, g_PerfFile);
                fputc('\n', g_PerfFile);
                fflush(g_PerfFile);
            }
            return;
        }

        pthread_mutex_lock(&g_LogMutex);
        const uint32_t next = (g_LogHead + 1) % LOG_LINE_CAPACITY;
        if (next == g_LogTail)
        {
            g_LogDropped++;
        }
        else
        {
            dmStrlCpy(g_LogLines[g_LogHead], line, LOG_LINE_SIZE);
            g_LogHead = next;
        }
        pthread_cond_signal(&g_LogCond);
        pthread_mutex_unlock(&g_LogMutex);
    }

    static void PerfFileOpen()
    {
        if (g_PerfFile)
            return;

        sceIoMkdir("ux0:data", 0777);
        sceIoMkdir("ux0:data/Defold", 0777);

        // Keep the file bounded across long test sessions. The analyzer reads
        // every launch in the file, so truncate only when it grows too large.
        const char* path = "ux0:data/Defold/perf.log";
        struct stat st;
        const bool reset = stat(path, &st) == 0 && st.st_size > (off_t) PERF_LOG_LIMIT;
        g_PerfFile = fopen(path, reset ? "wb" : "a");

        if (g_PerfFile)
        {
            g_LogHead = 0;
            g_LogTail = 0;
            g_LogDropped = 0;
            g_LogThreadRunning = true;
            if (pthread_create(&g_LogThread, NULL, PerfLogThread, NULL) == 0)
            {
                g_UseLogThread = true;
            }
            else
            {
                g_LogThreadRunning = false;
                g_UseLogThread = false;
            }
        }
    }

    // perf.log is appended so a multi-launch test keeps every launch. Lines are
    // handed to the writer thread so filesystem latency stays off the frame
    // thread.
    static void PerfLog(const char* format, ...)
    {
        char line[640];
        va_list args;
        va_start(args, format);
        vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        PerfQueueLine(line);
    }

    // Startup markers are also useful in log.txt, which is overwritten on every
    // launch. Keep the periodic reports in perf.log only.
    static void PerfLogBoth(const char* format, ...)
    {
        char line[640];
        va_list args;
        va_start(args, format);
        vsnprintf(line, sizeof(line), format, args);
        va_end(args);

        dmLogInfo("%s", line);
        PerfQueueLine(line);
    }

    static void PerfFileFlush()
    {
        if (g_UseLogThread)
        {
            pthread_mutex_lock(&g_LogMutex);
            pthread_cond_signal(&g_LogCond);
            pthread_mutex_unlock(&g_LogMutex);
        }
        else if (g_PerfFile)
        {
            fflush(g_PerfFile);
        }
    }

    static void FormatMemory(char* buffer, size_t size, const char* label)
    {
        SceKernelFreeMemorySizeInfo info = {};
        info.size = sizeof(info);
        struct mallinfo mi = mallinfo();
        const int result = sceKernelGetFreeMemorySize(&info);

        size_t vram_kib = 0;
        size_t ram_kib = 0;
#if !defined(DM_PLATFORM_VITA_HEADLESS)
        vram_kib = vglMemFree(VGL_MEM_VRAM) / 1024;
        ram_kib = vglMemFree(VGL_MEM_RAM) / 1024;
#endif

        if (result == 0)
        {
            dmSnPrintf(buffer, size,
                "%s: free_kib user=%d cdram=%d phycont=%d heap_kib used=%d free=%d arena=%d blocks=%d vgl_kib vram=%d ram=%d",
                label, info.size_user / 1024, info.size_cdram / 1024, info.size_phycont / 1024,
                (int) (mi.uordblks / 1024), (int) (mi.fordblks / 1024),
                (int) (mi.arena / 1024), (int) mi.ordblks,
                (int) vram_kib, (int) ram_kib);
        }
        else
        {
            dmSnPrintf(buffer, size,
                "%s: free memory query failed (%d) heap_kib used=%d free=%d arena=%d blocks=%d vgl_kib vram=%d ram=%d",
                label, result, (int) (mi.uordblks / 1024), (int) (mi.fordblks / 1024),
                (int) (mi.arena / 1024), (int) mi.ordblks,
                (int) vram_kib, (int) ram_kib);
        }
    }

    static void LogMemory(const char* label, bool mirror_to_log)
    {
        char buffer[512];
        FormatMemory(buffer, sizeof(buffer), label);
        if (mirror_to_log)
            dmLogInfo("%s", buffer);
        PerfLog("%s", buffer);
    }

    static void Report(uint64_t now)
    {
        const uint64_t report_start = dmTime::GetMonotonicTime();
        const uint32_t count = g_SampleCount;
        const uint32_t target_us = 1000000 / g_TargetFps;
        uint64_t sum_us = 0;
        uint32_t slow = 0;
        uint32_t drop = 0;

        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t dt = g_Samples[i];
            sum_us += dt;
            if (dt > target_us * 3 / 2)
                slow++;
            if (dt > target_us * 2)
                drop++;
        }

        memcpy(g_Sorted, g_Samples, count * sizeof(uint32_t));
        qsort(g_Sorted, count, sizeof(uint32_t), CompareU32);

        uint32_t p99 = g_Sorted[count * 99 / 100];
        if (p99 == 0)
            p99 = g_Sorted[count - 1];

        const double elapsed_s = (double) sum_us / 1000000.0;
        const double fps = count * 1000000.0 / (double) sum_us;
        const double avg_ms = (double) sum_us / count / 1000.0;
        const double p99_ms = (double) p99 / 1000.0;
        const double max_ms = (double) g_Sorted[count - 1] / 1000.0;
        const double draws_avg = (double) g_DrawSum / count;

        const uint64_t mem_start = dmTime::GetMonotonicTime();
        LogMemory("perf mem", false);
        const double mem_ms = (double) (dmTime::GetMonotonicTime() - mem_start) / 1000.0;
        const double report_ms = (double) (dmTime::GetMonotonicTime() - report_start) / 1000.0;
        PerfLog("perf %.1fs: frames=%u fps=%.1f frame_ms avg=%.2f p99=%.2f max=%.2f slow=%u drop=%u draws avg=%.1f max=%u report_ms=%.2f mem_ms=%.2f",
            elapsed_s, count, fps, avg_ms, p99_ms, max_ms, slow, drop, draws_avg, g_DrawMax, report_ms, mem_ms);
        PerfFileFlush();

        g_SampleCount = 0;
        g_DrawSum = 0;
        g_DrawMax = 0;
        g_StartUs = now;
    }

    void Initialize(dmConfigFile::HConfig config)
    {
        const int32_t enabled = dmConfigFile::GetInt(config, "vita.frame_stats", 0);
        float interval = dmConfigFile::GetFloat(config, "vita.frame_stats_interval", 5.0f);
        if (interval < 1.0f)
            interval = 1.0f;
        if (interval > 600.0f)
            interval = 600.0f;

        const int32_t target = dmConfigFile::GetInt(config, "display.update_frequency", 0);

        g_Enabled = enabled != 0;
        g_IntervalUs = (uint32_t) (interval * 1000000.0f);
        g_TargetFps = target > 0 ? (uint32_t) target : 60;

        Reset();

        if (g_Enabled)
        {
            PerfFileOpen();
            PerfLogBoth("=== launch time=%llu title=%s ===",
                (unsigned long long) dmTime::GetTime(),
                dmConfigFile::GetString(config, "project.title", ""));
            PerfLogBoth("Frame stats enabled: target %u fps, report every %.1f s",
                g_TargetFps, (double) g_IntervalUs / 1000000.0);
            PerfFileFlush();
        }
    }

    void Shutdown()
    {
        if (g_UseLogThread)
        {
            pthread_mutex_lock(&g_LogMutex);
            g_LogThreadRunning = false;
            pthread_cond_signal(&g_LogCond);
            pthread_mutex_unlock(&g_LogMutex);
            pthread_join(g_LogThread, NULL);
            g_UseLogThread = false;
        }

        if (g_PerfFile)
        {
            fflush(g_PerfFile);
            fclose(g_PerfFile);
            g_PerfFile = 0;
        }
    }

    void Reset()
    {
        g_SampleCount = 0;
        g_FrameDrawCalls = 0;
        g_DrawSum = 0;
        g_DrawMax = 0;
        g_WarmupRemaining = 60;
        g_FirstFrame = true;
        g_PrevUs = 0;
        g_StartUs = dmTime::GetMonotonicTime();
    }

    void OnResume()
    {
        if (!g_Enabled)
            return;

        // A suspension leaves a multi-second gap in the frame stream. Drop the
        // partial window so the next report is not dominated by the stall.
        g_SampleCount = 0;
        g_FrameDrawCalls = 0;
        g_DrawSum = 0;
        g_DrawMax = 0;
        g_WarmupRemaining = 60;
        g_FirstFrame = false;
        g_PrevUs = 0;
        g_StartUs = dmTime::GetMonotonicTime();

        PerfLogBoth("perf resume");
        LogMemory("perf mem", true);
        PerfFileFlush();
    }

    bool IsEnabled()
    {
        return g_Enabled;
    }

    void AddDrawCall()
    {
        if (g_Enabled)
            g_FrameDrawCalls++;
    }

    void EndFrame()
    {
        if (!g_Enabled)
            return;

        const uint64_t now = dmTime::GetMonotonicTime();

        if (g_PrevUs != 0 && g_WarmupRemaining == 0)
        {
            const uint64_t dt = now - g_PrevUs;
            if (g_SampleCount < SAMPLE_CAPACITY)
                g_Samples[g_SampleCount++] = (uint32_t) dt;
            g_DrawSum += g_FrameDrawCalls;
            if (g_FrameDrawCalls > g_DrawMax)
                g_DrawMax = g_FrameDrawCalls;
        }

        g_FrameDrawCalls = 0;
        g_PrevUs = now;

        if (g_FirstFrame)
        {
            g_FirstFrame = false;
            PerfLogBoth("First presented frame after %u ms", (unsigned) ((now - g_StartUs) / 1000));
            LogMemory("perf start", true);
            PerfFileFlush();
        }

        if (g_WarmupRemaining > 0)
        {
            // Resource loading and the first draws are not steady-state
            // pacing. Start the first report window after one second of frames.
            g_WarmupRemaining--;
            g_StartUs = now;
            return;
        }

        const uint64_t elapsed_us = now - g_StartUs;
        // Report at the configured interval, or early if the sample buffer is
        // full so the fps average always covers exactly the reported samples.
        if ((elapsed_us >= g_IntervalUs || g_SampleCount >= SAMPLE_CAPACITY) && g_SampleCount > 0)
            Report(now);
    }
}

#endif // __vita__ || DM_PLATFORM_VITA
