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

package com.dynamo.bob.pipeline;

import com.dynamo.bob.Platform;
import com.dynamo.graphics.proto.Graphics;
import com.dynamo.graphics.proto.Graphics.PlatformProfile;

import org.junit.Test;

import java.util.Arrays;
import java.util.List;

import static org.junit.Assert.assertEquals;

public class TextureProfilesBuilderTest {

    private static PlatformProfile platform(PlatformProfile.OS os) {
        return PlatformProfile.newBuilder().setOs(os).setMipmaps(false).build();
    }

    private static Graphics.TextureProfile profile(PlatformProfile... platforms) {
        return Graphics.TextureProfile.newBuilder().setName("test").addAllPlatforms(Arrays.asList(platforms)).build();
    }

    @Test
    public void testSpecificEntryDropsGeneric() {
        List<PlatformProfile> result = TextureProfilesBuilder.filterPlatformsForTarget(
                profile(platform(PlatformProfile.OS.OS_ID_GENERIC), platform(PlatformProfile.OS.OS_ID_VITA)),
                Platform.Armv7Vita);

        assertEquals(1, result.size());
        assertEquals(PlatformProfile.OS.OS_ID_VITA, result.get(0).getOs());
    }

    @Test
    public void testGenericIsFallbackOnly() {
        List<PlatformProfile> result = TextureProfilesBuilder.filterPlatformsForTarget(
                profile(platform(PlatformProfile.OS.OS_ID_GENERIC)),
                Platform.Armv7Vita);

        assertEquals(1, result.size());
        assertEquals(PlatformProfile.OS.OS_ID_GENERIC, result.get(0).getOs());
    }

    @Test
    public void testOtherPlatformEntryDoesNotDropGeneric() {
        List<PlatformProfile> result = TextureProfilesBuilder.filterPlatformsForTarget(
                profile(platform(PlatformProfile.OS.OS_ID_GENERIC), platform(PlatformProfile.OS.OS_ID_ANDROID)),
                Platform.Armv7Vita);

        assertEquals(1, result.size());
        assertEquals(PlatformProfile.OS.OS_ID_GENERIC, result.get(0).getOs());
    }

    @Test
    public void testOnlyTargetPlatformIsKept() {
        List<PlatformProfile> result = TextureProfilesBuilder.filterPlatformsForTarget(
                profile(platform(PlatformProfile.OS.OS_ID_GENERIC),
                        platform(PlatformProfile.OS.OS_ID_VITA),
                        platform(PlatformProfile.OS.OS_ID_ANDROID)),
                Platform.Armv7Vita);

        assertEquals(1, result.size());
        assertEquals(PlatformProfile.OS.OS_ID_VITA, result.get(0).getOs());
    }

    @Test
    public void testGenericFallbackForOtherTargets() {
        List<PlatformProfile> result = TextureProfilesBuilder.filterPlatformsForTarget(
                profile(platform(PlatformProfile.OS.OS_ID_GENERIC), platform(PlatformProfile.OS.OS_ID_VITA)),
                Platform.X86_64Linux);

        assertEquals(1, result.size());
        assertEquals(PlatformProfile.OS.OS_ID_GENERIC, result.get(0).getOs());
    }
}
