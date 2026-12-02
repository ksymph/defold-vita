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

#ifndef DM_PLATFORM_VITA_SETTINGS_H
#define DM_PLATFORM_VITA_SETTINGS_H

#if defined(__vita__) || defined(DM_PLATFORM_VITA)

#include <dmsdk/dlib/configfile.h>

// Project settings that the Vita platform layer needs before the engine opens
// the window. Keep this separate from dmVitaPerf so graphics setup does not
// depend on the measurement module.
namespace dmVitaSettings
{
    void Initialize(dmConfigFile::HConfig config);

    bool ShaderCacheEnabled();
    bool ShaderCacheClear();
    bool ShaderCacheCorrupt();
}

#endif // __vita__ || DM_PLATFORM_VITA

#endif // DM_PLATFORM_VITA_SETTINGS_H
