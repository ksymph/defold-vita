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

#include "platform_vita_settings.h"

#if defined(__vita__) || defined(DM_PLATFORM_VITA)

#include <dmsdk/dlib/log.h>

#include <stdlib.h>
#include <string.h>

namespace dmVitaSettings
{
    static bool g_ShaderCacheEnabled = true;
    static bool g_ShaderCacheClear = false;
    static bool g_ShaderCacheCorrupt = false;
    static void* g_TestReserve = 0;

    void Initialize(dmConfigFile::HConfig config)
    {
        g_ShaderCacheEnabled = dmConfigFile::GetInt(config, "vita.shader_cache", 1) != 0;
        g_ShaderCacheClear = dmConfigFile::GetInt(config, "vita.shader_cache_clear", 0) != 0;
        g_ShaderCacheCorrupt = dmConfigFile::GetInt(config, "vita.shader_cache_corrupt", 0) != 0;

        int reserve_mb = dmConfigFile::GetInt(config, "vita.test_reserve_mb", 0);
        if (reserve_mb < 0)
            reserve_mb = 0;
        if (reserve_mb > 256)
            reserve_mb = 256;
        if (reserve_mb > 0 && !g_TestReserve)
        {
            const size_t size = (size_t) reserve_mb * 1024 * 1024;
            g_TestReserve = malloc(size);
            if (g_TestReserve)
            {
                memset(g_TestReserve, 0xA5, size);
                dmLogInfo("Vita settings: reserved %d MiB to simulate low memory", reserve_mb);
            }
            else
            {
                dmLogWarning("Vita settings: could not reserve %d MiB for the low-memory test", reserve_mb);
            }
        }

        dmLogInfo("Vita settings: shader_cache=%s clear=%s corrupt=%s",
            g_ShaderCacheEnabled ? "on" : "off",
            g_ShaderCacheClear ? "on" : "off",
            g_ShaderCacheCorrupt ? "on" : "off");
    }

    bool ShaderCacheEnabled()
    {
        return g_ShaderCacheEnabled;
    }

    bool ShaderCacheClear()
    {
        return g_ShaderCacheClear;
    }

    bool ShaderCacheCorrupt()
    {
        return g_ShaderCacheCorrupt;
    }
}

#endif // __vita__ || DM_PLATFORM_VITA
