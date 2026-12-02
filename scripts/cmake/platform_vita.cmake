defold_log("platform_vita.cmake:")

# Public Vita platform (armv7-vita). Keep Vita-specific behavior in this module
# and in the Vita implementation files; do not enable the private-vendor path.

set(DEFOLD_PLATFORM_VITA ON CACHE BOOL "Defold Vita platform" FORCE)

# v1 uses Defold's OpenGL ES adapter on top of vitaGL. There is no compute,
# no desktop GL, and no PIC on the Vita.
set(DEFOLD_VITA_HEADLESS OFF CACHE BOOL "Build the Vita engine without the 2D graphics backend (Phase 1)")
if(DEFOLD_VITA_HEADLESS)
  set(DEFOLD_PLATFORM_GRAPHICS_LIBS graphics_null\;image\;graphics_transcoder_null CACHE STRING "Defold graphics libraries for Vita" FORCE)
  set(DEFOLD_PLATFORM_GRAPHICS_SYMBOLS GraphicsAdapterNull CACHE STRING "Defold graphics adapter symbols for Vita" FORCE)
else()
  set(DEFOLD_PLATFORM_GRAPHICS_LIBS graphics_opengles\;image\;graphics_transcoder_basisu\;basis_transcoder CACHE STRING "Defold graphics libraries for Vita" FORCE)
  set(DEFOLD_PLATFORM_GRAPHICS_SYMBOLS GraphicsAdapterOpenGLES CACHE STRING "Defold graphics adapter symbols for Vita" FORCE)
endif()
set(DEFOLD_PLATFORM_SUPPORTS_COMPUTE OFF CACHE BOOL "Vita has no compute support" FORCE)
set(DEFOLD_PLATFORM_SUPPORTS_FPIC OFF CACHE BOOL "Vita does not use position-independent code" FORCE)

# v1 has no networking/TLS. Exclude mbedtls' socket layer and use the Vita
# sslsocket stub instead.
set(DM_MBEDTLS_CUSTOM_NET ON CACHE BOOL "Vita has no mbedtls network layer" FORCE)

# Vita target baseline: ARMv7-A Cortex-A9 with NEON, hard-float ABI.
target_compile_definitions(defold_sdk INTERFACE
    DM_PLATFORM_VITA
    DM_DLIB_THREAD_HAS_NO_SYSCONF
    _GNU_SOURCE
    DM_HOSTFS=\"\")

# Headless builds use the null window; the 2D runtime uses the Vita backend.
if(DEFOLD_VITA_HEADLESS)
  target_compile_definitions(defold_sdk INTERFACE DM_PLATFORM_VITA_HEADLESS)
  set(DEFOLD_PLATFORM_WINDOW_LIBRARY platform_null CACHE STRING "Vita window library" FORCE)
  set(DEFOLD_PLATFORM_WINDOW_SOURCES "${DEFOLD_HOME}/engine/platform/src/platform_window_null.cpp;${DEFOLD_HOME}/engine/platform/src/platform_vita_perf.cpp;${DEFOLD_HOME}/engine/platform/src/platform_vita_settings.cpp" CACHE STRING "Vita window sources" FORCE)
else()
  set(DEFOLD_PLATFORM_WINDOW_LIBRARY platform CACHE STRING "Vita window library" FORCE)
  set(DEFOLD_PLATFORM_WINDOW_SOURCES "${DEFOLD_HOME}/engine/platform/src/platform_window_vita.cpp;${DEFOLD_HOME}/engine/platform/src/platform_vita_perf.cpp;${DEFOLD_HOME}/engine/platform/src/platform_vita_settings.cpp" CACHE STRING "Vita window sources" FORCE)
endif()

target_compile_options(defold_sdk INTERFACE
    -march=armv7-a
    -mfpu=neon
    -mfloat-abi=hard
    -mtune=cortex-a9
    -fno-short-enums
    -fno-pie
    -Wno-error=format-zero-length
    -fno-strict-aliasing
    -ffunction-sections
    -fdata-sections)

# vita-elf-create needs relocation information, so keep -Wl,-q on the link line
# in addition to the flags set by vita.toolchain.cmake.
target_link_options(defold_sdk INTERFACE
    -fno-short-enums
    -no-pie
    -Wl,--no-enum-size-warning
    -Wl,-q
    -Wl,--gc-sections)

# System libraries needed by the common runtime even before the graphics,
# input, and audio backends are implemented. Stub libraries come from VitaSDK.
set(DEFOLD_PLATFORM_SYSTEM_LIBS
    SceDisplay_stub
    SceCtrl_stub
    SceTouch_stub
    SceMotion_stub
    SceAudio_stub
    SceIofilemgr_stub
    SceKernelThreadMgr_stub
    SceKernelModulemgr_stub
    SceKernelThreadMgr_stub
    SceLibKernel_stub
    SceProcessmgr_stub
    SceSblSsMgr_stub
    SceSysmem_stub
    SceSysmodule_stub
    taihen_stub
    pthread
    m
    CACHE STRING "Vita system stub libraries" FORCE)

if(NOT DEFOLD_VITA_HEADLESS)
  # vitaGL and the GXM/shader-compiler libraries belong to the 2D runtime.
  list(APPEND DEFOLD_PLATFORM_SYSTEM_LIBS
    vitaGL
    vitashark
    SceShaccCgExt
    SceShaccCg_stub
    SceGxm_stub
    SceCommonDialog_stub
    SceAppMgr_stub
    SceAppUtil_stub
    SceKernelDmacMgr_stub
    SceDisplay_stub
    z
    mathneon)
  set(DEFOLD_PLATFORM_SYSTEM_LIBS ${DEFOLD_PLATFORM_SYSTEM_LIBS} CACHE STRING "Vita system stub libraries" FORCE)
endif()

target_link_libraries(defold_sdk INTERFACE ${DEFOLD_PLATFORM_SYSTEM_LIBS})

# vitaGL is linked by the graphics backend, not by every target.
set(DEFOLD_PLATFORM_GRAPHICS_LINK_LIBS vitaGL CACHE STRING "Vita graphics link libraries" FORCE)

defold_log("platform_vita: graphics=${DEFOLD_PLATFORM_GRAPHICS_LIBS}")
