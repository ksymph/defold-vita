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

// Phase 0 toolchain spike: a minimal 960x544 vitaGL triangle.
//
// This is intentionally not a Defold engine target. It proves that the pinned
// VitaSDK + vitaGL combination compiles, links through vita-elf-create, and
// packages into an installable VPK.

#include <vitaGL.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>

#define SPIKE_WIDTH  960
#define SPIKE_HEIGHT 544

// 0 renders continuously (normal demo); a positive value exits after that many
// frames, which lets an automated Vita3K run finish on its own.
#ifndef SPIKE_FRAMES
#define SPIKE_FRAMES 0
#endif

int main(int argc, char** argv)
{
    (void) argc;
    (void) argv;

    sceClibPrintf("vita triangle spike: %dx%d\n", SPIKE_WIDTH, SPIKE_HEIGHT);

    // Keep the window/input backend and graphics backend configuration aligned:
    // vitaGL owns the GXM context, the semantic mode is postponed, and vsync is
    // applied before the buffer swap.
    vglSetSemanticBindingMode(VGL_MODE_POSTPONED);
    if (!vglInitExtended(0x800000, SPIKE_WIDTH, SPIKE_HEIGHT, 0x6000000, SCE_GXM_MULTISAMPLE_NONE))
    {
        sceClibPrintf("vita triangle spike: vglInitExtended failed (is libshacccg.suprx installed?)\n");
        sceKernelExitProcess(1);
        return 1;
    }

    vglWaitVblankStart(GL_TRUE);

    glViewport(0, 0, SPIKE_WIDTH, SPIKE_HEIGHT);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, SPIKE_WIDTH, SPIKE_HEIGHT, 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    unsigned int frame = 0;
    for (;;)
    {
        glClear(GL_COLOR_BUFFER_BIT);

        glBegin(GL_TRIANGLES);
        glColor3f(1.0f, 0.25f, 0.25f);
        glVertex3f(SPIKE_WIDTH * 0.5f, 96.0f, 0.0f);
        glColor3f(0.25f, 1.0f, 0.45f);
        glVertex3f(96.0f, SPIKE_HEIGHT - 96.0f, 0.0f);
        glColor3f(0.35f, 0.55f, 1.0f);
        glVertex3f(SPIKE_WIDTH - 96.0f, SPIKE_HEIGHT - 96.0f, 0.0f);
        glEnd();

        vglSwapBuffers(GL_FALSE);

        ++frame;
        if (SPIKE_FRAMES > 0 && frame >= SPIKE_FRAMES)
        {
            break;
        }
    }

    sceClibPrintf("vita triangle spike: rendered %u frames\n", frame);
    sceKernelExitProcess(0);
    return 0;
}
