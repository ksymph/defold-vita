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

package com.dynamo.bob.bundle;

import org.junit.Test;

import static org.junit.Assert.assertEquals;

public class VitaBundlerTest {

    // Verifies project.version and vita.app_version are normalized to the
    // APP_VER form the Vita tools expect. Regression guard: params.sfo rejected
    // the default "1.0" before the bundler learned to format it.
    @Test
    public void testNormalizeVersion() {
        assertEquals("01.00", VitaBundler.normalizeVersion("1.0"));
        assertEquals("01.02", VitaBundler.normalizeVersion("1.2"));
        assertEquals("12.34", VitaBundler.normalizeVersion("12.34"));
        assertEquals("01.02", VitaBundler.normalizeVersion("1.2.3"));
        assertEquals("01.00", VitaBundler.normalizeVersion("not-a-version"));
        assertEquals("01.00", VitaBundler.normalizeVersion("100.0"));
        assertEquals("01.00", VitaBundler.normalizeVersion(""));
    }

    // Verifies parental levels outside the Vita range fall back to 0 instead of
    // producing an invalid param.sfo.
    @Test
    public void testClampParentalLevel() {
        assertEquals(0, VitaBundler.clampParentalLevel(-1));
        assertEquals(0, VitaBundler.clampParentalLevel(0));
        assertEquals(5, VitaBundler.clampParentalLevel(5));
        assertEquals(11, VitaBundler.clampParentalLevel(11));
        assertEquals(0, VitaBundler.clampParentalLevel(12));
    }
}
