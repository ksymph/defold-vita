defold_log("platform_vita.cmake:")

# Public Vita platform (armv7-vita). Keep Vita-specific behavior in this module
# and in the Vita implementation files; do not enable the private-vendor path.

set(DEFOLD_PLATFORM_VITA ON CACHE BOOL "Defold Vita platform" FORCE)

# v1 uses Defold's OpenGL ES adapter on top of vitaGL. There is no compute,
# no desktop GL, and no PIC on the Vita.
set(DEFOLD_PLATFORM_GRAPHICS_LIBS graphics_opengles CACHE STRING "Defold graphics libraries for Vita" FORCE)
set(DEFOLD_PLATFORM_GRAPHICS_SYMBOLS GraphicsAdapterOpenGLES CACHE STRING "Defold graphics adapter symbols for Vita" FORCE)
set(DEFOLD_PLATFORM_SUPPORTS_COMPUTE OFF CACHE BOOL "Vita has no compute support" FORCE)
set(DEFOLD_PLATFORM_SUPPORTS_FPIC OFF CACHE BOOL "Vita does not use position-independent code" FORCE)

# Vita target baseline: ARMv7-A Cortex-A9 with NEON, hard-float ABI.
target_compile_definitions(defold_sdk INTERFACE
    DM_PLATFORM_VITA
    DM_HOSTFS=\"\")

target_compile_options(defold_sdk INTERFACE
    -march=armv7-a
    -mfpu=neon
    -mfloat-abi=hard
    -mtune=cortex-a9
    -fno-strict-aliasing
    -ffunction-sections
    -fdata-sections)

# vita-elf-create needs relocation information, so keep -Wl,-q on the link line
# in addition to the flags set by vita.toolchain.cmake.
target_link_options(defold_sdk INTERFACE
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
    SceAudioOut_stub
    SceIofilemgr_stub
    SceKernelThreadMgr_stub
    SceKernelModulemgr_stub
    SceLibKernel_stub
    SceProcessmgr_stub
    SceSysmem_stub
    CACHE STRING "Vita system stub libraries" FORCE)

# vitaGL is linked by the graphics backend, not by every target.
set(DEFOLD_PLATFORM_GRAPHICS_LINK_LIBS vitaGL CACHE STRING "Vita graphics link libraries" FORCE)

defold_log("platform_vita: graphics=${DEFOLD_PLATFORM_GRAPHICS_LIBS}")
