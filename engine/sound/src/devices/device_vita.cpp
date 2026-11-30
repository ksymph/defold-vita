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

// PlayStation Vita audio output through sceAudioOut. v1 uses one blocking
// stereo port at 48 kHz with 16-bit interleaved frames. The MAIN port only
// accepts 48 kHz; the sound system resamples project audio to the device rate.

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include <psp2/audioout.h>

#include <dlib/log.h>

#include "sound.h"

namespace dmDeviceVita
{
    struct VitaDevice
    {
        int      m_Port;
        uint32_t m_Grain;
        uint32_t m_MixRate;
        bool     m_Open;
        int16_t* m_Buffer;
    };

    static uint32_t RoundGrain(uint32_t frame_count)
    {
        if (frame_count == 0)
            frame_count = 1024;
        // sceAudioOut requires a multiple of 64 samples.
        frame_count = (frame_count + 63) & ~63u;
        if (frame_count < 64)
            frame_count = 64;
        if (frame_count > 2048)
            frame_count = 2048;
        return frame_count;
    }

    dmSound::Result DeviceVitaOpen(const dmSound::OpenDeviceParams* params, dmSound::HDevice* device)
    {
        VitaDevice* vita = new VitaDevice;
        memset(vita, 0, sizeof(*vita));
        vita->m_Grain = RoundGrain(params ? params->m_FrameCount : 0);
        vita->m_MixRate = 48000;

        int port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, vita->m_Grain,
                                       vita->m_MixRate, SCE_AUDIO_OUT_MODE_STEREO);
        if (port < 0)
        {
            dmLogError("sceAudioOutOpenPort failed: 0x%08X (grain %u, rate %u)",
                       (unsigned int)port, (unsigned int)vita->m_Grain,
                       (unsigned int)vita->m_MixRate);
            delete vita;
            return dmSound::RESULT_UNKNOWN_ERROR;
        }

        vita->m_Buffer = (int16_t*)malloc(vita->m_Grain * 2 * sizeof(int16_t));
        vita->m_Port = port;
        vita->m_Open = true;
        *device = vita;
        return dmSound::RESULT_OK;
    }

    void DeviceVitaClose(dmSound::HDevice device)
    {
        VitaDevice* vita = (VitaDevice*)device;
        if (!vita)
            return;
        if (vita->m_Open)
            sceAudioOutReleasePort(vita->m_Port);
        free(vita->m_Buffer);
        delete vita;
    }

    dmSound::Result DeviceVitaQueue(dmSound::HDevice device, const void* samples, uint32_t frame_count)
    {
        VitaDevice* vita = (VitaDevice*)device;
        if (!vita || !vita->m_Open)
            return dmSound::RESULT_UNKNOWN_ERROR;
        const int16_t* source = (const int16_t*)samples;
        if (frame_count != vita->m_Grain)
        {
            if (frame_count > vita->m_Grain)
                return dmSound::RESULT_INVALID_STREAM_DATA;
            memcpy(vita->m_Buffer, source, frame_count * 2 * sizeof(int16_t));
            memset(vita->m_Buffer + frame_count * 2, 0,
                   (vita->m_Grain - frame_count) * 2 * sizeof(int16_t));
            source = vita->m_Buffer;
        }

        int result = sceAudioOutOutput(vita->m_Port, source);
        return result >= 0 ? dmSound::RESULT_OK : dmSound::RESULT_UNKNOWN_ERROR;
    }

    uint32_t DeviceVitaFreeBufferSlots(dmSound::HDevice device)
    {
        VitaDevice* vita = (VitaDevice*)device;
        return (vita && vita->m_Open) ? 1 : 0;
    }

    void DeviceVitaDeviceInfo(dmSound::HDevice device, dmSound::DeviceInfo* info)
    {
        VitaDevice* vita = (VitaDevice*)device;
        memset(info, 0, sizeof(*info));
        info->m_MixRate = vita ? vita->m_MixRate : 48000;
        info->m_FrameCount = vita ? vita->m_Grain : 0;
        info->m_DSPImplementation = dmSound::DSPIMPL_TYPE_CPU;
        info->m_UseNonInterleaved = 0;
        info->m_UseFloats = 0;
    }

    void DeviceVitaRestart(dmSound::HDevice device)
    {
        VitaDevice* vita = (VitaDevice*)device;
        if (vita && vita->m_Open)
        {
            int volumes[2] = { SCE_AUDIO_VOLUME_0DB, SCE_AUDIO_VOLUME_0DB };
            sceAudioOutSetVolume(vita->m_Port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), volumes);
        }
    }

    void DeviceVitaStop(dmSound::HDevice device)
    {
        VitaDevice* vita = (VitaDevice*)device;
        if (vita && vita->m_Open)
        {
            int volumes[2] = { 0, 0 };
            sceAudioOutSetVolume(vita->m_Port, (SceAudioOutChannelFlag)(SCE_AUDIO_VOLUME_FLAG_L_CH | SCE_AUDIO_VOLUME_FLAG_R_CH), volumes);
        }
    }

    DM_DECLARE_SOUND_DEVICE(DefaultSoundDevice, "default", DeviceVitaOpen, DeviceVitaClose, DeviceVitaQueue,
                            DeviceVitaFreeBufferSlots, 0, DeviceVitaDeviceInfo, DeviceVitaRestart, DeviceVitaStop);
}
