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

// PlayStation Vita sockets.
//
// v1 does not initialize SceNet. The POSIX implementation is reused so that
// the existing API links, but no interface enumeration is available and
// dLib::FeaturesSupported reports all socket features as unsupported.

#include "socket.h"

namespace dmSocket
{
    void GetIfAddresses(IfAddr* addresses, uint32_t addresses_count, uint32_t* count)
    {
        (void)addresses;
        (void)addresses_count;
        *count = 0;
    }
}

#include "socket_posix.cpp"
