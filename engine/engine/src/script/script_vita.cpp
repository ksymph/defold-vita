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

#include <assert.h>
#include <string.h>

#include <dmsdk/script/script.h>
#include <dmsdk/dlib/log.h>
#include <dlib/math.h>

extern "C"
{
    #include <lua/lua.h>
    #include <lua/lauxlib.h>
}

#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/motion.h>
#include <psp2/touch.h>

namespace dmEngine
{
    static bool g_MotionSamplingStarted = false;
    static bool g_TouchSamplingStarted[SCE_TOUCH_PORT_MAX_NUM] = { false, false };
    static bool g_TouchPanelInfoValid[SCE_TOUCH_PORT_MAX_NUM] = { false, false };
    static SceTouchPanelInfo g_TouchPanelInfo[SCE_TOUCH_PORT_MAX_NUM];

    static void EnsureMotionSampling()
    {
        if (g_MotionSamplingStarted)
            return;

        int result = sceMotionStartSampling();
        if (result >= 0 || result == SCE_MOTION_ERROR_ALREADY_SAMPLING)
            g_MotionSamplingStarted = true;
    }

    static void EnsureTouchSampling(int port)
    {
        if (port < 0 || port >= SCE_TOUCH_PORT_MAX_NUM)
            return;

        if (!g_TouchPanelInfoValid[port])
        {
            memset(&g_TouchPanelInfo[port], 0, sizeof(g_TouchPanelInfo[port]));
            g_TouchPanelInfoValid[port] = sceTouchGetPanelInfo(port, &g_TouchPanelInfo[port]) >= 0;
        }

        if (!g_TouchSamplingStarted[port] &&
            sceTouchSetSamplingState(port, SCE_TOUCH_SAMPLING_STATE_START) >= 0)
            g_TouchSamplingStarted[port] = true;
    }

    static void PushVector3(lua_State* L, const char* name, float x, float y, float z)
    {
        lua_createtable(L, 0, 3);
        lua_pushnumber(L, x);
        lua_setfield(L, -2, "x");
        lua_pushnumber(L, y);
        lua_setfield(L, -2, "y");
        lua_pushnumber(L, z);
        lua_setfield(L, -2, "z");
        lua_setfield(L, -2, name);
    }

/*# Vita touch input
 *
 * Returns the touches currently reported by one of the Vita touch panels.
 * Front touches also arrive through Defold's normal touch input; the rear
 * panel is only available through this function.
 *
 * @name vita.get_touch
 * @param panel [type:string] `"front"` or `"rear"`
 * @return touches [type:table] array of touches with `id`, `x`, `y`, `u`, `v`,
 * and `force` fields. `x`/`y` are in the 960x544 screen space; `u`/`v` are
 * normalized 0..1 coordinates. Both use the same bottom-left origin as Defold's
 * input and GUI coordinates. The array is empty when the panel is not touched.
 *
 * @examples
 *
 * ```lua
 * local touches = vita.get_touch("rear")
 * for i = 1, #touches do
 *     local touch = touches[i]
 *     print(touch.id, touch.x, touch.y)
 * end
 * ```
 */
    static int Vita_GetTouch(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 1);

        const char* panel = luaL_checkstring(L, 1);
        int port;
        if (strcmp(panel, "front") == 0)
        {
            port = SCE_TOUCH_PORT_FRONT;
        }
        else if (strcmp(panel, "rear") == 0 || strcmp(panel, "back") == 0)
        {
            port = SCE_TOUCH_PORT_BACK;
        }
        else
        {
            return DM_LUA_ERROR("Expected \"front\" or \"rear\"");
        }

        EnsureTouchSampling(port);

        SceTouchData data;
        memset(&data, 0, sizeof(data));
        int count = sceTouchPeek(port, &data, 1);
        if (count <= 0)
        {
            lua_newtable(L);
            return 1;
        }

        const SceTouchPanelInfo& info = g_TouchPanelInfo[port];
        bool have_info = g_TouchPanelInfoValid[port] &&
                         info.maxAaX > info.minAaX && info.maxAaY > info.minAaY;

        lua_createtable(L, data.reportNum, 0);
        for (uint32_t i = 0; i < data.reportNum; ++i)
        {
            const SceTouchReport& report = data.report[i];

            // SceTouch reports use a top-left origin. Defold and GUI scripts use
            // a bottom-left origin, so flip the vertical axis here.
            float u, v;
            if (have_info)
            {
                u = (report.x - info.minAaX) / (float)(info.maxAaX - info.minAaX);
                v = 1.0f - (report.y - info.minAaY) / (float)(info.maxAaY - info.minAaY);
            }
            else
            {
                u = report.x / 1920.0f;
                v = 1.0f - report.y / 1088.0f;
            }
            u = dmMath::Clamp(u, 0.0f, 1.0f);
            v = dmMath::Clamp(v, 0.0f, 1.0f);

            lua_createtable(L, 0, 6);
            lua_pushinteger(L, (lua_Integer)report.id);
            lua_setfield(L, -2, "id");
            lua_pushnumber(L, u * 960.0f);
            lua_setfield(L, -2, "x");
            lua_pushnumber(L, v * 544.0f);
            lua_setfield(L, -2, "y");
            lua_pushnumber(L, u);
            lua_setfield(L, -2, "u");
            lua_pushnumber(L, v);
            lua_setfield(L, -2, "v");
            lua_pushinteger(L, (lua_Integer)report.force);
            lua_setfield(L, -2, "force");
            lua_rawseti(L, -2, (int)i + 1);
        }

        return 1;
    }

/*# Vita motion sensors
 *
 * Returns the latest accelerometer, gyroscope, and orientation sample. The
 * accelerometer is also available through Defold's normal input system when
 * `input.use_accelerometer` is enabled in `game.project`.
 *
 * @name vita.get_motion
 * @return motion [type:table|nil] `acceleration` in m/s², `angular_velocity` in
 * radians/second, `orientation` as a quaternion, and `timestamp`. Returns `nil`
 * when the motion sensors are unavailable.
 *
 * @examples
 *
 * ```lua
 * local motion = vita.get_motion()
 * if motion then
 *     print(motion.acceleration.x, motion.angular_velocity.z)
 * end
 * ```
 */
    static int Vita_GetMotion(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 1);

        EnsureMotionSampling();

        SceMotionState state;
        memset(&state, 0, sizeof(state));
        if (!g_MotionSamplingStarted || sceMotionGetState(&state) < 0)
        {
            lua_pushnil(L);
            return 1;
        }

        lua_createtable(L, 0, 4);
        PushVector3(L, "acceleration",
                    state.acceleration.x * 9.80665f,
                    state.acceleration.y * 9.80665f,
                    state.acceleration.z * 9.80665f);
        PushVector3(L, "angular_velocity",
                    state.angularVelocity.x,
                    state.angularVelocity.y,
                    state.angularVelocity.z);

        lua_createtable(L, 0, 4);
        lua_pushnumber(L, state.deviceQuat.x);
        lua_setfield(L, -2, "x");
        lua_pushnumber(L, state.deviceQuat.y);
        lua_setfield(L, -2, "y");
        lua_pushnumber(L, state.deviceQuat.z);
        lua_setfield(L, -2, "z");
        lua_pushnumber(L, state.deviceQuat.w);
        lua_setfield(L, -2, "w");
        lua_setfield(L, -2, "orientation");

        lua_pushinteger(L, (lua_Integer)state.timestamp);
        lua_setfield(L, -2, "timestamp");
        return 1;
    }

/*# Vita hardware information
 *
 * Returns the console model and firmware version. Firmware versions can be
 * spoofed on modified systems, so treat the value as informational.
 *
 * @name vita.get_info
 * @return info [type:table] `device` (`"vita"` or `"vita_tv"`), `model` (the
 * raw model value), and `firmware` (the firmware version string).
 *
 * @examples
 *
 * ```lua
 * local info = vita.get_info()
 * print(info.device, info.firmware)
 * ```
 */
    static int Vita_GetInfo(lua_State* L)
    {
        DM_LUA_STACK_CHECK(L, 1);

        int model = sceKernelGetModel();
        const char* device = model == SCE_KERNEL_MODEL_VITATV ? "vita_tv" : "vita";

        SceKernelSystemSwVersion version;
        memset(&version, 0, sizeof(version));
        version.size = sizeof(version);

        const char* firmware = "";
        if (sceKernelGetSystemSwVersion(&version) >= 0)
            firmware = version.versionString;

        lua_createtable(L, 0, 3);
        lua_pushstring(L, device);
        lua_setfield(L, -2, "device");
        lua_pushinteger(L, model);
        lua_setfield(L, -2, "model");
        lua_pushlstring(L, firmware, strnlen(firmware, sizeof(version.versionString)));
        lua_setfield(L, -2, "firmware");
        return 1;
    }

    static const luaL_reg Vita_methods[] =
    {
        { "get_touch", Vita_GetTouch },
        { "get_motion", Vita_GetMotion },
        { "get_info", Vita_GetInfo },
        { 0, 0 }
    };

    void ScriptVitaInitialize(lua_State* L)
    {
        int top = lua_gettop(L);
        luaL_register(L, "vita", Vita_methods);
        lua_pop(L, 1);
        assert(top == lua_gettop(L));
    }
}
