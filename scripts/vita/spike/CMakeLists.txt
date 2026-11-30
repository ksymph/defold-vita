cmake_minimum_required(VERSION 3.20)

# Standalone Phase 0 toolchain spike. Configure with the VitaSDK toolchain:
#   cmake -S scripts/vita/spike -B /tmp/vita-spike-build -G Ninja \
#         -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
project(vita_triangle_spike LANGUAGES C)

if(NOT VITA)
    message(FATAL_ERROR "This spike must be configured with VitaSDK's vita.toolchain.cmake")
endif()

if(NOT DEFINED VITA_ELF_CREATE OR NOT DEFINED VITA_MAKE_FSELF OR
   NOT DEFINED VITA_MKSFOEX OR NOT DEFINED VITA_PACK_VPK)
    message(FATAL_ERROR "VitaSDK packaging tools are not defined; check vita.toolchain.cmake")
endif()

set(SPIKE_TITLE_ID "DEFOLDSPK")
set(SPIKE_TITLE "Defold Vita Triangle Spike")
set(SPIKE_FRAMES "0" CACHE STRING "Render this many frames and exit (0 = run continuously)")

add_executable(vita_triangle triangle.c)

if(SPIKE_FRAMES GREATER 0)
    target_compile_definitions(vita_triangle PRIVATE SPIKE_FRAMES=${SPIKE_FRAMES})
endif()

target_compile_options(vita_triangle PRIVATE
    -march=armv7-a
    -mfpu=neon
    -mfloat-abi=hard
    -mtune=cortex-a9
    -Wl,-q)

# The packaged vitaGL is linked with the same VitaSDK libraries as its own
# immediate-mode sample. Keep this list explicit so missing packages fail here.
target_link_libraries(vita_triangle PRIVATE
    vitaGL
    stdc++
    SceLibKernel_stub
    SceAppMgr_stub
    SceAppUtil_stub
    SceCommonDialog_stub
    SceGxm_stub
    SceDisplay_stub
    SceSysmodule_stub
    SceKernelDmacMgr_stub
    SceCtrl_stub
    vitashark
    SceShaccCgExt
    SceShaccCg_stub
    taihen_stub
    mathneon
    zip
    z
    m
    c)

set(SPIKE_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}")
set(SPIKE_ELF "${SPIKE_BUILD_DIR}/vita_triangle")
set(SPIKE_VELF "${SPIKE_BUILD_DIR}/vita_triangle.velf")
set(SPIKE_SELF "${SPIKE_BUILD_DIR}/eboot.bin")
set(SPIKE_SFO "${SPIKE_BUILD_DIR}/param.sfo")
set(SPIKE_VPK "${SPIKE_BUILD_DIR}/vita_triangle.vpk")

add_custom_command(
    OUTPUT "${SPIKE_VELF}"
    COMMAND "${VITA_ELF_CREATE}" "${SPIKE_ELF}" "${SPIKE_VELF}"
    DEPENDS vita_triangle
    COMMENT "Creating Sony ELF vita_triangle.velf"
    VERBATIM)

add_custom_command(
    OUTPUT "${SPIKE_SELF}"
    COMMAND "${VITA_MAKE_FSELF}" -s "${SPIKE_VELF}" "${SPIKE_SELF}"
    DEPENDS "${SPIKE_VELF}"
    COMMENT "Creating eboot.bin"
    VERBATIM)

add_custom_command(
    OUTPUT "${SPIKE_SFO}"
    COMMAND "${VITA_MKSFOEX}" -s "TITLE_ID=${SPIKE_TITLE_ID}" "${SPIKE_TITLE}" "${SPIKE_SFO}"
    COMMENT "Creating param.sfo"
    VERBATIM)

add_custom_command(
    OUTPUT "${SPIKE_VPK}"
    COMMAND "${VITA_PACK_VPK}" -s "${SPIKE_SFO}" -b "${SPIKE_SELF}" "${SPIKE_VPK}"
    DEPENDS "${SPIKE_SFO}" "${SPIKE_SELF}"
    COMMENT "Creating vita_triangle.vpk"
    VERBATIM)

add_custom_target(vita_triangle_vpk ALL DEPENDS "${SPIKE_VPK}")
