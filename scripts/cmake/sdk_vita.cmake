defold_log("sdk_vita.cmake:")

# Resolve the VitaSDK root. Prefer an explicit -DVITASDK, then the environment
# variable documented by VitaSDK, then the conventional local/global locations.
if(NOT VITASDK)
    if(DEFINED ENV{VITASDK} AND EXISTS "$ENV{VITASDK}")
        set(VITASDK "$ENV{VITASDK}" CACHE PATH "Path to VitaSDK root")
    elseif(EXISTS "$ENV{HOME}/vitasdk")
        set(VITASDK "$ENV{HOME}/vitasdk" CACHE PATH "Path to VitaSDK root")
    elseif(EXISTS "/usr/local/vitasdk")
        set(VITASDK "/usr/local/vitasdk" CACHE PATH "Path to VitaSDK root")
    endif()
endif()

if(NOT VITASDK OR NOT EXISTS "${VITASDK}")
    message(FATAL_ERROR
        "sdk_vita: VitaSDK not found. Set the VITASDK environment variable or "
        "pass -DVITASDK=<path>. Expected layout: <vitasdk>/bin/arm-vita-eabi-gcc")
endif()

set(DEFOLD_VITA_TOOL_SUFFIX "")
if(CMAKE_HOST_WIN32)
    set(DEFOLD_VITA_TOOL_SUFFIX ".exe")
endif()

# Tools required to build and package a Vita executable. Fail early with a
# single actionable message instead of a missing-command failure mid-build.
set(_DEFOLD_VITA_REQUIRED_TOOLS
    arm-vita-eabi-gcc
    arm-vita-eabi-g++
    arm-vita-eabi-ar
    arm-vita-eabi-ld
    arm-vita-eabi-strip
    arm-vita-eabi-objcopy
    arm-vita-eabi-readelf
    arm-vita-eabi-nm
    vita-elf-create
    vita-make-fself
    vita-mksfoex
    vita-pack-vpk)

set(_DEFOLD_VITA_MISSING_TOOLS)
foreach(_DEFOLD_VITA_TOOL IN LISTS _DEFOLD_VITA_REQUIRED_TOOLS)
    set(_DEFOLD_VITA_TOOL_PATH "${VITASDK}/bin/${_DEFOLD_VITA_TOOL}${DEFOLD_VITA_TOOL_SUFFIX}")
    if(NOT EXISTS "${_DEFOLD_VITA_TOOL_PATH}")
        list(APPEND _DEFOLD_VITA_MISSING_TOOLS "${_DEFOLD_VITA_TOOL}")
    endif()
endforeach()
if(_DEFOLD_VITA_MISSING_TOOLS)
    string(JOIN ", " _DEFOLD_VITA_MISSING_TOOLS_TEXT ${_DEFOLD_VITA_MISSING_TOOLS})
    message(FATAL_ERROR
        "sdk_vita: VitaSDK at ${VITASDK} is incomplete; missing: ${_DEFOLD_VITA_MISSING_TOOLS_TEXT}. "
        "Reinstall or update the VitaSDK channel.")
endif()
unset(_DEFOLD_VITA_MISSING_TOOLS)
unset(_DEFOLD_VITA_MISSING_TOOLS_TEXT)
unset(_DEFOLD_VITA_TOOL)
unset(_DEFOLD_VITA_TOOL_PATH)

# CMake needs the VitaSDK toolchain file before project() enables the
# compilers. Respect an explicit toolchain selection.
set(_DEFOLD_VITA_TOOLCHAIN_FILE "${VITASDK}/share/vita.toolchain.cmake")
if(NOT EXISTS "${_DEFOLD_VITA_TOOLCHAIN_FILE}")
    message(FATAL_ERROR
        "sdk_vita: Missing VitaSDK CMake toolchain: ${_DEFOLD_VITA_TOOLCHAIN_FILE}")
endif()
if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${_DEFOLD_VITA_TOOLCHAIN_FILE}" CACHE FILEPATH "VitaSDK CMake toolchain file" FORCE)
elseif(NOT CMAKE_TOOLCHAIN_FILE STREQUAL "${_DEFOLD_VITA_TOOLCHAIN_FILE}")
    defold_log("sdk_vita: Using caller-provided CMAKE_TOOLCHAIN_FILE: ${CMAKE_TOOLCHAIN_FILE}")
endif()

# Packaging tools used by custom commands (also set by vita.toolchain.cmake, but
# keep them available when a caller substitutes its own toolchain file).
set(VITA_ELF_CREATE "${VITASDK}/bin/vita-elf-create${DEFOLD_VITA_TOOL_SUFFIX}" CACHE PATH "vita-elf-create" FORCE)
set(VITA_MAKE_FSELF "${VITASDK}/bin/vita-make-fself${DEFOLD_VITA_TOOL_SUFFIX}" CACHE PATH "vita-make-fself" FORCE)
set(VITA_MKSFOEX   "${VITASDK}/bin/vita-mksfoex${DEFOLD_VITA_TOOL_SUFFIX}"   CACHE PATH "vita-mksfoex" FORCE)
set(VITA_PACK_VPK  "${VITASDK}/bin/vita-pack-vpk${DEFOLD_VITA_TOOL_SUFFIX}"  CACHE PATH "vita-pack-vpk" FORCE)

# vitaGL is installed separately from the core VitaSDK channel. The engine
# graphics backend is not built in Phase 0, so report it rather than fail.
set(DEFOLD_VITA_VITAGL_INCLUDE "${VITASDK}/arm-vita-eabi/include/vitaGL.h")
set(DEFOLD_VITA_VITAGL_LIBRARY "${VITASDK}/arm-vita-eabi/lib/libvitaGL.a")
if(NOT EXISTS "${DEFOLD_VITA_VITAGL_INCLUDE}" OR NOT EXISTS "${DEFOLD_VITA_VITAGL_LIBRARY}")
    message(WARNING
        "sdk_vita: vitaGL not found in ${VITASDK}. Install it with "
        "'vdpm install vita/vitaGL' before building the graphics backend.")
else()
    defold_log("sdk_vita: vitaGL: ${DEFOLD_VITA_VITAGL_LIBRARY}")
    # The packaged VitaSDK build of vitaGL omits HAVE_SHADER_CACHE, which makes
    # vglSetShaderCachePath() a no-op and recompiles every shader on launch.
    if(CMAKE_NM)
        execute_process(
            COMMAND "${CMAKE_NM}" -g "${DEFOLD_VITA_VITAGL_LIBRARY}"
            OUTPUT_VARIABLE _DEFOLD_VITA_VITAGL_SYMBOLS
            ERROR_QUIET)
        if(NOT _DEFOLD_VITA_VITAGL_SYMBOLS MATCHES "vgl_shader_cache_path")
            message(WARNING
                "sdk_vita: vitaGL was built without HAVE_SHADER_CACHE=1; "
                "runtime shaders will not be cached. Run "
                "scripts/vita/build_vitagl.sh to install a cache-enabled build.")
        endif()
        unset(_DEFOLD_VITA_VITAGL_SYMBOLS)
    endif()
endif()

if(EXISTS "${VITASDK}/version_info.txt")
    file(STRINGS "${VITASDK}/version_info.txt" _DEFOLD_VITA_VERSION_LINE REGEX "^Built at" LIMIT_COUNT 1)
    if(_DEFOLD_VITA_VERSION_LINE)
        string(REPLACE "Built at " "" DEFOLD_VITA_SDK_BUILD_DATE "${_DEFOLD_VITA_VERSION_LINE}")
        set(DEFOLD_VITA_SDK_BUILD_DATE "${DEFOLD_VITA_SDK_BUILD_DATE}" CACHE STRING "VitaSDK build date" FORCE)
        defold_log("sdk_vita: VitaSDK built at ${DEFOLD_VITA_SDK_BUILD_DATE}")
    endif()
    unset(_DEFOLD_VITA_VERSION_LINE)
endif()

defold_log("sdk_vita: VITASDK=${VITASDK}")
defold_log("sdk_vita: Toolchain=${CMAKE_TOOLCHAIN_FILE}")

set(DEFOLD_SDK_VITA_INCLUDED ON)
