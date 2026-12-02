// Copyright 2020-2026 The Defold Foundation
// Copyright 2014-2020 King
// Copyright 2009-2014 Ragnar Svensson, Christian Murray
// Licensed under the Defold License version 1.0 (the "License"); you may not use
// this file except in compliance with the License.
//
// You may obtain a copy of the License at
// https://www.defold.com/license
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.

// PlayStation Vita window/input backend.
//
// vitaGL owns the GXM context and must be initialized on this thread. There is
// no auxiliary GL context; all GL calls stay on the caller thread.

#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include <sys/stat.h>

#include <psp2/appmgr.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/motion.h>
#include <psp2/power.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/clib.h>
#include <psp2/io/stat.h>
#include <vitaGL.h>

#include <dlib/array.h>
#include <dlib/dstrings.h>
#include <dlib/log.h>
#include <dlib/path.h>
#include <dlib/time.h>

#include "window.hpp"
#include "platform_window_constants.h"
#include "platform_vita_perf.h"
#include "platform_vita_settings.h"

#define VITA_WIDTH  960
#define VITA_HEIGHT 544

// Bump this when the vitaGL shader-cache format or build flags change so a
// previously written cache cannot be loaded by an incompatible library.
#define VITA_SHADER_CACHE_DIR "shader_cache_v1"

#define VITA_GAMEPAD_GUID "56544100000000000000000000000000"
#define VITA_GAMEPAD_NAME "PS Vita Controller"

// Hardware bring-up logging must not depend on engine config or the log system.
// It is safe to leave in release builds: failures are ignored.
static void VitaBootLog(const char* format, ...)
{
    static uint64_t boot_start = 0;
    uint64_t now = dmTime::GetMonotonicTime();
    if (boot_start == 0)
        boot_start = now;

    char message[480];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    char buffer[512];
    dmSnPrintf(buffer, sizeof(buffer), "[%u ms] %s", (unsigned)((now - boot_start) / 1000), message);

    sceIoMkdir("ux0:data", 0777);
    sceIoMkdir("ux0:data/Defold", 0777);
    SceUID fd = sceIoOpen("ux0:data/Defold/boot.log",
        SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0777);
    if (fd >= 0)
    {
        sceIoWrite(fd, buffer, strlen(buffer));
        sceIoWrite(fd, "\n", 1);
        sceIoClose(fd);
    }
    sceClibPrintf("VITA-BOOT: %s\n", buffer);
}

struct VitaTouch
{
    bool     m_Active;
    uint32_t m_Id;
    int32_t  m_X;
    int32_t  m_Y;
};

struct dmWindow
{
    WindowCreateParams m_CreateParams;
    uint32_t           m_WindowWidth;
    uint32_t           m_WindowHeight;
    uint32_t           m_WindowOpened             : 1;
    uint32_t           m_StateCursor              : 1;
    uint32_t           m_StateCursorLock          : 1;
    uint32_t           m_StateCursorAccelerometer : 1;
    uint32_t           m_StateKeyboard            : 3;
    uint32_t           m_SwapInterval             : 1;
    uint32_t           m_InitializedVitaGL        : 1;
    uint32_t           m_ResumePending            : 1;

    uint64_t           m_LastPollUs;
    int64_t            m_LastPollWall;
    SceCtrlData        m_Pad;
    bool               m_PadValid;
    SceMotionState     m_Motion;
    bool               m_MotionValid;
    VitaTouch          m_Touches[8];
    WindowTouchData    m_PendingTouches[8];
    uint32_t           m_PendingTouchCount;
};

namespace dmPlatform
{
    static bool EnsureDirectory(const char* path)
    {
        // VitaSDK's newlib maps mkdir() to sceIo; nested paths are created here
        // because the only users are fixed engine directories.
        char buffer[256];
        dmStrlCpy(buffer, path, sizeof(buffer));
        for (char* p = buffer + 1; *p; ++p)
        {
            if (*p == '/')
            {
                *p = '\0';
                mkdir(buffer, 0777);
                *p = '/';
            }
        }
        mkdir(buffer, 0777);
        return true;
    }

    static void CountCacheFiles(const char* path, int* count, int depth)
    {
        if (depth <= 0)
            return;

        SceUID dir = sceIoDopen(path);
        if (dir < 0)
            return;

        SceIoDirent entry;
        while (sceIoDread(dir, &entry) > 0)
        {
            if (strcmp(entry.d_name, ".") == 0 || strcmp(entry.d_name, "..") == 0)
                continue;

            if (SCE_S_ISDIR(entry.d_stat.st_mode))
            {
                char child[512];
                dmSnPrintf(child, sizeof(child), "%s/%s", path, entry.d_name);
                CountCacheFiles(child, count, depth - 1);
            }
            else
            {
                (*count)++;
            }
        }
        sceIoClose(dir);
    }

    static void RemoveCacheFiles(const char* path, int depth)
    {
        if (depth <= 0)
            return;

        SceUID dir = sceIoDopen(path);
        if (dir < 0)
            return;

        SceIoDirent entry;
        while (sceIoDread(dir, &entry) > 0)
        {
            if (strcmp(entry.d_name, ".") == 0 || strcmp(entry.d_name, "..") == 0)
                continue;

            char child[512];
            dmSnPrintf(child, sizeof(child), "%s/%s", path, entry.d_name);
            if (SCE_S_ISDIR(entry.d_stat.st_mode))
            {
                RemoveCacheFiles(child, depth - 1);
                sceIoRmdir(child);
            }
            else
            {
                sceIoRemove(child);
            }
        }
        sceIoClose(dir);
    }

    // Diagnostic path for the cache-recovery test: truncate every cache file to
    // a short, invalid payload so vitaGL has to discard and rebuild it.
    static void CorruptCacheFiles(const char* path, int depth)
    {
        if (depth <= 0)
            return;

        SceUID dir = sceIoDopen(path);
        if (dir < 0)
            return;

        static const uint8_t junk[8] = { 0xA5, 0x5A, 0x00, 0xFF, 0x13, 0x37, 0x42, 0x99 };
        SceIoDirent entry;
        while (sceIoDread(dir, &entry) > 0)
        {
            if (strcmp(entry.d_name, ".") == 0 || strcmp(entry.d_name, "..") == 0)
                continue;

            char child[512];
            dmSnPrintf(child, sizeof(child), "%s/%s", path, entry.d_name);
            if (SCE_S_ISDIR(entry.d_stat.st_mode))
            {
                CorruptCacheFiles(child, depth - 1);
            }
            else
            {
                SceUID fd = sceIoOpen(child, SCE_O_WRONLY | SCE_O_TRUNC, 0777);
                if (fd >= 0)
                {
                    sceIoWrite(fd, junk, sizeof(junk));
                    sceIoClose(fd);
                }
            }
        }
        sceIoClose(dir);
    }

    static void GetTitleId(char* title_id, uint32_t title_id_len)
    {
        dmStrlCpy(title_id, "DEFOLDVIT", title_id_len);
        // Parameter 12 is the nine-character title id on SceAppMgr.
        if (sceAppMgrAppParamGetString(0, 12, title_id, title_id_len) < 0)
            dmStrlCpy(title_id, "DEFOLDVIT", title_id_len);

        for (char* p = title_id; *p; ++p)
        {
            if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
                  (*p >= '0' && *p <= '9') || *p == '_'))
                *p = '_';
        }
    }

    // Keep shader caches per title. Several homebrew games share
    // ux0:data/Defold, and a cache keyed only by shader source hash could be
    // reused by a different game after a title switch.
    static void GetShaderCachePath(char* path, uint32_t path_len)
    {
        char title_id[16];
        GetTitleId(title_id, sizeof(title_id));
        dmSnPrintf(path, path_len, "ux0:data/Defold/%s/%s",
            title_id, VITA_SHADER_CACHE_DIR);
    }

    static void ResetTouches(dmWindow* window)
    {
        memset(window->m_Touches, 0, sizeof(window->m_Touches));
        window->m_PendingTouchCount = 0;
    }

    static void PollPad(dmWindow* window)
    {
        if (sceCtrlPeekBufferPositive(0, &window->m_Pad, 1) > 0)
        {
            window->m_PadValid = true;
        }
    }

    static void PollMotion(dmWindow* window)
    {
        if (window->m_StateCursorAccelerometer && sceMotionGetState(&window->m_Motion) >= 0)
        {
            window->m_MotionValid = true;
        }
    }

    static void PollTouch(dmWindow* window)
    {
        SceTouchData data;
        int count = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &data, 1);
        if (count < 0)
        {
            data.reportNum = 0;
        }

        bool seen[8] = {};
        window->m_PendingTouchCount = 0;

        for (uint32_t i = 0; i < data.reportNum && window->m_PendingTouchCount < 8; ++i)
        {
            const SceTouchReport& report = data.report[i];
            const int32_t x = (int32_t)(report.x / 2);
            const int32_t y = (int32_t)(report.y / 2);

            VitaTouch* touch = 0;
            for (uint32_t t = 0; t < 8; ++t)
            {
                if (window->m_Touches[t].m_Active && window->m_Touches[t].m_Id == report.id)
                {
                    touch = &window->m_Touches[t];
                    seen[t] = true;
                    break;
                }
            }

            WindowTouchData* out = &window->m_PendingTouches[window->m_PendingTouchCount++];
            memset(out, 0, sizeof(*out));
            out->m_Id = report.id;
            out->m_X = x;
            out->m_Y = y;
            out->m_TapCount = 1;

            if (!touch)
            {
                for (uint32_t t = 0; t < 8; ++t)
                {
                    if (!window->m_Touches[t].m_Active)
                    {
                        touch = &window->m_Touches[t];
                        seen[t] = true;
                        touch->m_Active = true;
                        touch->m_Id = report.id;
                        touch->m_X = x;
                        touch->m_Y = y;
                        break;
                    }
                }
                out->m_Phase = 0; // PHASE_BEGAN
            }
            else
            {
                out->m_DX = x - touch->m_X;
                out->m_DY = y - touch->m_Y;
                out->m_Phase = (out->m_DX == 0 && out->m_DY == 0) ? 2 : 1;
                touch->m_X = x;
                touch->m_Y = y;
            }
        }

        // Emit one ended/cancelled report for touches that disappeared.
        for (uint32_t t = 0; t < 8; ++t)
        {
            if (window->m_Touches[t].m_Active && !seen[t] &&
                window->m_PendingTouchCount < 8)
            {
                WindowTouchData* out = &window->m_PendingTouches[window->m_PendingTouchCount++];
                memset(out, 0, sizeof(*out));
                out->m_Id = window->m_Touches[t].m_Id;
                out->m_X = window->m_Touches[t].m_X;
                out->m_Y = window->m_Touches[t].m_Y;
                out->m_Phase = 3; // PHASE_ENDED
                window->m_Touches[t].m_Active = false;
            }
        }
    }

#if !defined(DM_PLATFORM_VENDOR)
    bool GetWindowClientSize(HWindow window, uint32_t* width, uint32_t* height)
    {
        if (!window->m_WindowOpened)
            return false;
        *width = window->m_WindowWidth;
        *height = window->m_WindowHeight;
        return true;
    }

    bool IsWindowResizeSupported(HWindow)
    {
        return false;
    }

    NativeWindowId GetNativeWindowId(HWindow)
    {
        NativeWindowId identity = {};
        return identity;
    }

    float GetDisplayDensity(HWindow)
    {
        return 96.0f;
    }
#endif

    HWindow NewWindow()
    {
        dmWindow* wnd = new dmWindow();
        memset(wnd, 0, sizeof(dmWindow));
        return wnd;
    }

    void DeleteWindow(HWindow window)
    {
        delete window;
    }

    WindowResult OpenWindow(HWindow window, const WindowCreateParams& params)
    {
        dmVitaPerf::Reset();

        if (window->m_WindowOpened)
            return WINDOW_RESULT_WINDOW_ALREADY_OPENED;

        window->m_CreateParams = params;
        window->m_WindowWidth = params.m_Width ? params.m_Width : VITA_WIDTH;
        window->m_WindowHeight = params.m_Height ? params.m_Height : VITA_HEIGHT;
        window->m_SwapInterval = 1;

        char title_id[16];
        GetTitleId(title_id, sizeof(title_id));
        VitaBootLog("OpenWindow start %ux%u title=%s",
            window->m_WindowWidth, window->m_WindowHeight, title_id);

        char cache_path[DMPATH_MAX_PATH];
        GetShaderCachePath(cache_path, sizeof(cache_path));
        EnsureDirectory(cache_path);
        VitaBootLog("shader cache directory ready: %s", cache_path);

        const bool cache_enabled = dmVitaSettings::ShaderCacheEnabled();
        if (cache_enabled)
        {
            if (dmVitaSettings::ShaderCacheClear())
            {
                RemoveCacheFiles(cache_path, 4);
                VitaBootLog("shader cache cleared");
            }
            if (dmVitaSettings::ShaderCacheCorrupt())
            {
                CorruptCacheFiles(cache_path, 4);
                VitaBootLog("shader cache corrupted for test");
            }

            int cache_before = 0;
            CountCacheFiles(cache_path, &cache_before, 4);
            VitaBootLog("shader cache files before %d", cache_before);
            vglSetShaderCachePath(cache_path);
            VitaBootLog("shader cache path set");
        }
        else
        {
            VitaBootLog("shader cache disabled");
        }

        vglSetSemanticBindingMode(VGL_MODE_POSTPONED);
        VitaBootLog("calling vglInitExtended");

        // vitaGL returns its "resolution fallback" flag here, not a success
        // flag: GL_FALSE is the normal successful result. Do not treat it as
        // failure or the splash thread is left spinning with no graphics context.
        GLboolean init_result = vglInitExtended(0x800000, window->m_WindowWidth,
            window->m_WindowHeight, 0x6000000, SCE_GXM_MULTISAMPLE_NONE);
        VitaBootLog("vglInitExtended returned %d", (int)init_result);
        if (cache_enabled)
        {
            int cache_files = 0;
            CountCacheFiles(cache_path, &cache_files, 4);
            VitaBootLog("shader cache files %d", cache_files);
        }
        window->m_InitializedVitaGL = 1;
        window->m_WindowOpened = 1;
        window->m_PadValid = false;
        window->m_MotionValid = false;
        window->m_LastPollUs = 0;
        window->m_LastPollWall = 0;
        window->m_ResumePending = 0;
        ResetTouches(window);

        sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
        sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
        VitaBootLog("OpenWindow done");
        return WINDOW_RESULT_OK;
    }

    void CloseWindow(HWindow window)
    {
        VitaBootLog("CloseWindow");
        window->m_InitializedVitaGL = 0;
        window->m_WindowOpened = 0;
        window->m_WindowWidth = 0;
        window->m_WindowHeight = 0;
        ResetTouches(window);
    }

    uint32_t GetWindowWidth(HWindow window)
    {
        return window->m_WindowWidth;
    }

    uint32_t GetWindowHeight(HWindow window)
    {
        return window->m_WindowHeight;
    }

    bool GetSafeArea(HWindow window, WindowSafeArea* out)
    {
        const uint32_t width = GetWindowWidth(window);
        const uint32_t height = GetWindowHeight(window);
        out->m_X = 0;
        out->m_Y = 0;
        out->m_Width = width;
        out->m_Height = height;
        out->m_InsetLeft = 0;
        out->m_InsetTop = 0;
        out->m_InsetRight = 0;
        out->m_InsetBottom = 0;
        return width > 0 && height > 0;
    }

    void GetReservedAreas(HWindow window, dmArray<WindowReservedArea>& areas)
    {
        areas.SetSize(0);
    }

    uint32_t GetReservedAreas(HWindow window, const WindowReservedArea** areas)
    {
        *areas = 0;
        return 0;
    }

    uint32_t GetWindowStateParam(HWindow window, WindowState state)
    {
        switch (state)
        {
            case WINDOW_STATE_OPENED: return window->m_WindowOpened;
            case WINDOW_STATE_FSAA_SAMPLES: return window->m_CreateParams.m_Samples;
            default: break;
        }
        return 0;
    }

    float GetDisplayScaleFactor(HWindow)
    {
        return 1.0f;
    }

    uintptr_t GetProcAddress(HWindow, const char* proc_name)
    {
        return (uintptr_t)vglGetProcAddress(proc_name);
    }

    int32_t OpenGLGetDefaultFramebufferId()
    {
        return 0;
    }

    int32_t GetKey(HWindow, int32_t)
    {
        return 0;
    }

    int32_t GetMouseButton(HWindow window, int32_t button)
    {
        if (button != 0)
            return 0;
        for (uint32_t i = 0; i < window->m_PendingTouchCount; ++i)
        {
            const WindowTouchData& touch = window->m_PendingTouches[i];
            if (touch.m_Phase != 3)
                return 1;
        }
        return 0;
    }

    int32_t GetMouseWheel(HWindow)
    {
        return 0;
    }

    bool IsMouseLeftButtonFromTouch(HWindow)
    {
        return true;
    }

    bool IsMousePositionFromTouch(HWindow)
    {
        return true;
    }

    void GetMousePosition(HWindow window, int32_t* x, int32_t* y)
    {
        if (window->m_PendingTouchCount > 0)
        {
            if (x) *x = window->m_PendingTouches[0].m_X;
            if (y) *y = window->m_PendingTouches[0].m_Y;
            return;
        }
        if (x) *x = 0;
        if (y) *y = 0;
    }

    uint32_t GetTouchData(HWindow window, WindowTouchData* touch_data, uint32_t touch_data_count)
    {
        uint32_t count = window->m_PendingTouchCount < touch_data_count ? window->m_PendingTouchCount : touch_data_count;
        memcpy(touch_data, window->m_PendingTouches, count * sizeof(WindowTouchData));
        return count;
    }

    bool GetAcceleration(HWindow window, float* x, float* y, float* z)
    {
        if (!window->m_MotionValid)
        {
            if (x) *x = 0.0f;
            if (y) *y = 0.0f;
            if (z) *z = 0.0f;
            return false;
        }
        if (x) *x = window->m_Motion.acceleration.x * 9.80665f;
        if (y) *y = window->m_Motion.acceleration.y * 9.80665f;
        if (z) *z = window->m_Motion.acceleration.z * 9.80665f;
        return true;
    }

    const char* GetJoystickDeviceName(HWindow window, uint32_t joystick_index)
    {
        return (window->m_WindowOpened && joystick_index == 0) ? VITA_GAMEPAD_NAME : 0;
    }

    const char* GetJoystickDeviceGuid(HWindow window, uint32_t joystick_index)
    {
        return (window->m_WindowOpened && joystick_index == 0) ? VITA_GAMEPAD_GUID : 0;
    }

    uint32_t GetJoystickAxes(HWindow window, uint32_t joystick_index, float* values, uint32_t values_capacity)
    {
        if (joystick_index != 0 || values_capacity < 4)
            return 0;
        PollPad(window);
        const SceCtrlData& pad = window->m_Pad;
        // SDL convention: Y grows downward.
        values[0] = ((int32_t)pad.lx - 128) / 128.0f;
        values[1] = ((int32_t)pad.ly - 128) / 128.0f;
        values[2] = ((int32_t)pad.rx - 128) / 128.0f;
        values[3] = ((int32_t)pad.ry - 128) / 128.0f;
        return 4;
    }

    uint32_t GetJoystickHats(HWindow window, uint32_t joystick_index, uint8_t* values, uint32_t values_capacity)
    {
        if (joystick_index != 0 || values_capacity < 1)
            return 0;
        PollPad(window);
        uint8_t hat = 0;
        if (window->m_Pad.buttons & SCE_CTRL_UP)    hat |= 1;
        if (window->m_Pad.buttons & SCE_CTRL_RIGHT) hat |= 2;
        if (window->m_Pad.buttons & SCE_CTRL_DOWN)  hat |= 4;
        if (window->m_Pad.buttons & SCE_CTRL_LEFT)  hat |= 8;
        values[0] = hat;
        return 1;
    }

    uint32_t GetJoystickButtons(HWindow window, uint32_t joystick_index, uint8_t* values, uint32_t values_capacity)
    {
        if (joystick_index != 0 || values_capacity < 10)
            return 0;
        PollPad(window);
        const uint32_t b = window->m_Pad.buttons;
        values[0] = (b & SCE_CTRL_CROSS) ? 1 : 0;
        values[1] = (b & SCE_CTRL_CIRCLE) ? 1 : 0;
        values[2] = (b & SCE_CTRL_SQUARE) ? 1 : 0;
        values[3] = (b & SCE_CTRL_TRIANGLE) ? 1 : 0;
        values[4] = (b & SCE_CTRL_LTRIGGER) ? 1 : 0;
        values[5] = (b & SCE_CTRL_RTRIGGER) ? 1 : 0;
        values[6] = (b & SCE_CTRL_SELECT) ? 1 : 0;
        values[7] = (b & SCE_CTRL_START) ? 1 : 0;
        values[8] = (b & SCE_CTRL_L3) ? 1 : 0;
        values[9] = (b & SCE_CTRL_R3) ? 1 : 0;
        return 10;
    }

    void SetWindowTitle(HWindow, const char*)
    {
    }

    void SetWindowSize(HWindow window, uint32_t width, uint32_t height)
    {
        window->m_WindowWidth = width;
        window->m_WindowHeight = height;
    }

    void SetWindowPosition(HWindow, int32_t, int32_t)
    {
    }

    void SetSwapInterval(HWindow window, uint32_t swap_interval)
    {
        window->m_SwapInterval = swap_interval ? 1 : 0;
    }

    void ShowWindow(HWindow)
    {
    }

    void HideWindow(HWindow)
    {
    }

    void IconifyWindow(HWindow)
    {
    }

    static void PollSystemEvents(dmWindow* window)
    {
        // The Vita only reports the resume half of a suspend/resume cycle. Let
        // the engine reset its frame clock and resume sound/physics when it
        // arrives; without this the first post-resume frame carries the whole
        // suspension time as its delta.
        //
        // The event can stay pending (Vita3K's stub returns it every call), so
        // only treat it as a resume after the frame loop has actually been
        // stalled. That also prevents a repeated event from resetting the
        // clock every frame.
        const uint64_t now = dmTime::GetMonotonicTime();
        const int64_t wall = (int64_t) time(NULL);
        if (window->m_LastPollUs != 0 && now - window->m_LastPollUs > 500000)
            window->m_ResumePending = 1;
        // CLOCK_MONOTONIC may stop while the process is suspended. The RTC
        // keeps running, so a jump of more than a second is also a resume.
        if (window->m_LastPollWall != 0 && wall > window->m_LastPollWall + 1)
            window->m_ResumePending = 1;
        window->m_LastPollUs = now;
        window->m_LastPollWall = wall;

        SceAppMgrSystemEvent event;
        if (sceAppMgrReceiveSystemEvent(&event) != 0 ||
            event.systemEvent != SCE_APPMGR_SYSTEMEVENT_ON_RESUME ||
            !window->m_ResumePending)
        {
            return;
        }

        window->m_ResumePending = 0;

        VitaBootLog("resume event");
        dmVitaPerf::OnResume();

        if (window->m_CreateParams.m_IconifyCallback)
        {
            window->m_CreateParams.m_IconifyCallback(
                window->m_CreateParams.m_IconifyCallbackUserData, 0);
        }
        if (window->m_CreateParams.m_FocusCallback)
        {
            window->m_CreateParams.m_FocusCallback(
                window->m_CreateParams.m_FocusCallbackUserData, 1);
        }
    }

    void PollEvents(HWindow window)
    {
        PollSystemEvents(window);
        PollTouch(window);
        PollMotion(window);
    }

    void SwapBuffers(HWindow window)
    {
        static bool logged_first_swap = false;
        if (!logged_first_swap)
        {
            VitaBootLog("first SwapBuffers");
            logged_first_swap = true;
        }
        if (window->m_SwapInterval)
            vglWaitVblankStart(GL_TRUE);
        vglSwapBuffers(GL_FALSE);
        dmVitaPerf::EndFrame();
    }

    void SetDeviceState(HWindow window, WindowDeviceState state, bool op1)
    {
        SetDeviceState(window, state, op1, false);
    }

    void SetDeviceState(HWindow window, WindowDeviceState state, bool op1, bool)
    {
        switch (state)
        {
            case WINDOW_DEVICE_STATE_CURSOR:
                window->m_StateCursor = op1;
                window->m_StateCursorLock = !op1;
                break;
            case WINDOW_DEVICE_STATE_ACCELEROMETER:
                window->m_StateCursorAccelerometer = op1;
                if (op1)
                    sceMotionStartSampling();
                else
                    sceMotionStopSampling();
                break;
            case WINDOW_DEVICE_STATE_KEYBOARD_DEFAULT:
                window->m_StateKeyboard = op1 ? 1 : 0;
                break;
            default:
                break;
        }
    }

    bool GetDeviceState(HWindow window, WindowDeviceState state)
    {
        switch (state)
        {
            case WINDOW_DEVICE_STATE_CURSOR:              return window->m_StateCursor;
            case WINDOW_DEVICE_STATE_CURSOR_LOCK:         return window->m_StateCursorLock;
            case WINDOW_DEVICE_STATE_ACCELEROMETER:       return window->m_StateCursorAccelerometer;
            case WINDOW_DEVICE_STATE_JOYSTICK_PRESENT:    return window->m_WindowOpened;
            case WINDOW_DEVICE_STATE_KEYBOARD_DEFAULT:    return window->m_StateKeyboard == 1;
            default: break;
        }
        return false;
    }

    bool GetDeviceState(HWindow window, WindowDeviceState state, int32_t op1)
    {
        if (state == WINDOW_DEVICE_STATE_JOYSTICK_PRESENT)
            return op1 == 0 && window->m_WindowOpened;
        return GetDeviceState(window, state);
    }

    void SetKeyboardCharCallback(HWindow, FWindowAddKeyboardCharCallback, void*)
    {
    }

    void SetKeyboardMarkedTextCallback(HWindow, FWindowSetMarkedTextCallback, void*)
    {
    }

    void SetKeyboardDeviceChangedCallback(HWindow, FWindowDeviceChangedCallback, void*)
    {
    }

    void SetGamepadEventCallback(HWindow, FWindowGamepadEventCallback, void*)
    {
    }

    void* AcquireAuxContext(HWindow)
    {
        return 0;
    }

    void UnacquireAuxContext(HWindow, void*)
    {
    }

    int32_t TriggerCloseCallback(HWindow window)
    {
        if (window->m_CreateParams.m_CloseCallback)
            return window->m_CreateParams.m_CloseCallback(window->m_CreateParams.m_CloseCallbackUserData);
        return 0;
    }

    const int PLATFORM_KEY_START           = 0;
    const int PLATFORM_JOYSTICK_LAST       = 0;
    const int PLATFORM_KEY_ESC             = 1;
    const int PLATFORM_KEY_F1              = 2;
    const int PLATFORM_KEY_F2              = 3;
    const int PLATFORM_KEY_F3              = 4;
    const int PLATFORM_KEY_F4              = 5;
    const int PLATFORM_KEY_F5              = 6;
    const int PLATFORM_KEY_F6              = 7;
    const int PLATFORM_KEY_F7              = 8;
    const int PLATFORM_KEY_F8              = 9;
    const int PLATFORM_KEY_F9              = 10;
    const int PLATFORM_KEY_F10             = 11;
    const int PLATFORM_KEY_F11             = 12;
    const int PLATFORM_KEY_F12             = 13;
    const int PLATFORM_KEY_UP              = 14;
    const int PLATFORM_KEY_DOWN            = 15;
    const int PLATFORM_KEY_LEFT            = 16;
    const int PLATFORM_KEY_RIGHT           = 17;
    const int PLATFORM_KEY_LSHIFT          = 18;
    const int PLATFORM_KEY_RSHIFT          = 19;
    const int PLATFORM_KEY_LCTRL           = 20;
    const int PLATFORM_KEY_RCTRL           = 21;
    const int PLATFORM_KEY_LALT            = 22;
    const int PLATFORM_KEY_RALT            = 23;
    const int PLATFORM_KEY_TAB             = 24;
    const int PLATFORM_KEY_ENTER           = 25;
    const int PLATFORM_KEY_BACKSPACE       = 26;
    const int PLATFORM_KEY_INSERT          = 27;
    const int PLATFORM_KEY_DEL             = 28;
    const int PLATFORM_KEY_PAGEUP          = 29;
    const int PLATFORM_KEY_PAGEDOWN        = 30;
    const int PLATFORM_KEY_HOME            = 31;
    const int PLATFORM_KEY_END             = 32;
    const int PLATFORM_KEY_KP_0            = 33;
    const int PLATFORM_KEY_KP_1            = 34;
    const int PLATFORM_KEY_KP_2            = 35;
    const int PLATFORM_KEY_KP_3            = 36;
    const int PLATFORM_KEY_KP_4            = 37;
    const int PLATFORM_KEY_KP_5            = 38;
    const int PLATFORM_KEY_KP_6            = 39;
    const int PLATFORM_KEY_KP_7            = 40;
    const int PLATFORM_KEY_KP_8            = 41;
    const int PLATFORM_KEY_KP_9            = 42;
    const int PLATFORM_KEY_KP_DIVIDE       = 43;
    const int PLATFORM_KEY_KP_MULTIPLY     = 44;
    const int PLATFORM_KEY_KP_SUBTRACT     = 45;
    const int PLATFORM_KEY_KP_ADD          = 46;
    const int PLATFORM_KEY_KP_DECIMAL      = 47;
    const int PLATFORM_KEY_KP_EQUAL        = 48;
    const int PLATFORM_KEY_KP_ENTER        = 49;
    const int PLATFORM_KEY_KP_NUM_LOCK     = 50;
    const int PLATFORM_KEY_CAPS_LOCK       = 51;
    const int PLATFORM_KEY_SCROLL_LOCK     = 52;
    const int PLATFORM_KEY_PAUSE           = 53;
    const int PLATFORM_KEY_LSUPER          = 54;
    const int PLATFORM_KEY_RSUPER          = 55;
    const int PLATFORM_KEY_MENU            = 56;
    const int PLATFORM_KEY_BACK            = 57;

    const int PLATFORM_MOUSE_BUTTON_LEFT   = 0;
    const int PLATFORM_MOUSE_BUTTON_RIGHT  = 1;
    const int PLATFORM_MOUSE_BUTTON_MIDDLE = 2;
    const int PLATFORM_MOUSE_BUTTON_1      = 0;
    const int PLATFORM_MOUSE_BUTTON_2      = 1;
    const int PLATFORM_MOUSE_BUTTON_3      = 2;
    const int PLATFORM_MOUSE_BUTTON_4      = 3;
    const int PLATFORM_MOUSE_BUTTON_5      = 4;
    const int PLATFORM_MOUSE_BUTTON_6      = 5;
    const int PLATFORM_MOUSE_BUTTON_7      = 6;
    const int PLATFORM_MOUSE_BUTTON_8      = 7;

    const int PLATFORM_JOYSTICK_1          = 0;
    const int PLATFORM_JOYSTICK_2          = 1;
    const int PLATFORM_JOYSTICK_3          = 2;
    const int PLATFORM_JOYSTICK_4          = 3;
    const int PLATFORM_JOYSTICK_5          = 4;
    const int PLATFORM_JOYSTICK_6          = 5;
    const int PLATFORM_JOYSTICK_7          = 6;
    const int PLATFORM_JOYSTICK_8          = 7;
    const int PLATFORM_JOYSTICK_9          = 8;
    const int PLATFORM_JOYSTICK_10         = 9;
    const int PLATFORM_JOYSTICK_11         = 10;
    const int PLATFORM_JOYSTICK_12         = 11;
    const int PLATFORM_JOYSTICK_13         = 12;
    const int PLATFORM_JOYSTICK_14         = 13;
    const int PLATFORM_JOYSTICK_15         = 14;
    const int PLATFORM_JOYSTICK_16         = 15;
}
