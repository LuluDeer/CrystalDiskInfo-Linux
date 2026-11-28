# linux/cmake/Toolchain-musl.cmake
#
# Cross toolchain for truly static CLI builds. Select a musl triplet with
# -DCDI_MUSL_ARCH=<triplet> and pass a compiler prefix with
# -DCDI_MUSL_TOOLCHAIN_PREFIX=/path/to/triplet/bin/triplet-
#
# Supported triplets:
#   x86_64-linux-musl
#   aarch64-linux-musl
#   armv7l-linux-musleabihf
#   i686-linux-musl

set(CDI_MUSL_ARCH "x86_64-linux-musl" CACHE STRING
    "musl target triplet used for the static CLI build")
set_property(CACHE CDI_MUSL_ARCH PROPERTY STRINGS
    x86_64-linux-musl
    aarch64-linux-musl
    armv7l-linux-musleabihf
    i686-linux-musl
)

set(CDI_MUSL_TOOLCHAIN_PREFIX "" CACHE STRING
    "Compiler prefix ending in '-', e.g. /opt/cross/x86_64-linux-musl/bin/x86_64-linux-musl-")
set(CDI_MUSL_SYSROOT "" CACHE PATH
    "Target sysroot; defaults to the parent of the toolchain prefix bin directory")

if(CDI_MUSL_TOOLCHAIN_PREFIX STREQUAL "")
    set(CDI_MUSL_TOOLCHAIN_PREFIX
        "/opt/cross/${CDI_MUSL_ARCH}/bin/${CDI_MUSL_ARCH}-"
        CACHE STRING "Compiler prefix ending in '-'" FORCE)
elseif(NOT CDI_MUSL_TOOLCHAIN_PREFIX MATCHES "-$")
    set(CDI_MUSL_TOOLCHAIN_PREFIX "${CDI_MUSL_TOOLCHAIN_PREFIX}-"
        CACHE STRING "Compiler prefix ending in '-'" FORCE)
endif()

set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_VERSION 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# CPU baselines from PLAN 1.9. x86-64 has no SSE4/AVX requirement; armv7-a
# is used without forcing NEON.
if(CDI_MUSL_ARCH STREQUAL "x86_64-linux-musl")
    set(CMAKE_SYSTEM_PROCESSOR x86_64)
    set(_cdi_cpu_flags "-march=x86-64 -mtune=generic")
elseif(CDI_MUSL_ARCH STREQUAL "aarch64-linux-musl")
    set(CMAKE_SYSTEM_PROCESSOR aarch64)
    set(_cdi_cpu_flags "-march=armv8-a")
elseif(CDI_MUSL_ARCH STREQUAL "armv7l-linux-musleabihf")
    set(CMAKE_SYSTEM_PROCESSOR armv7l)
    set(_cdi_cpu_flags "-march=armv7-a -mfpu=vfpv3 -mfloat-abi=hard")
elseif(CDI_MUSL_ARCH STREQUAL "i686-linux-musl")
    set(CMAKE_SYSTEM_PROCESSOR i686)
    set(_cdi_cpu_flags "-march=i686 -msse2 -mno-sse3")
else()
    message(FATAL_ERROR
        "Unsupported CDI_MUSL_ARCH='${CDI_MUSL_ARCH}'. "
        "Expected one of: x86_64-linux-musl, aarch64-linux-musl, "
        "armv7l-linux-musleabihf, i686-linux-musl.")
endif()

set(CMAKE_C_COMPILER   "${CDI_MUSL_TOOLCHAIN_PREFIX}gcc")
set(CMAKE_CXX_COMPILER "${CDI_MUSL_TOOLCHAIN_PREFIX}g++")

if(CDI_MUSL_SYSROOT STREQUAL "")
    get_filename_component(_cdi_toolchain_bin "${CDI_MUSL_TOOLCHAIN_PREFIX}" DIRECTORY)
    get_filename_component(CDI_MUSL_SYSROOT "${_cdi_toolchain_bin}" DIRECTORY)
    set(CDI_MUSL_SYSROOT "${CDI_MUSL_SYSROOT}" CACHE PATH "Target sysroot" FORCE)
endif()

set(CMAKE_SYSROOT "${CDI_MUSL_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH "${CDI_MUSL_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Static musl: no glibc, no NSS, no runtime dlopen dependency.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build only static libraries" FORCE)
set(_cdi_static_defs "-DCDI_STATIC_MUSL=1 -DCDI_NO_NSS=1 -DCDI_NO_DLOPEN=1")
set(CMAKE_C_FLAGS_INIT
    "${_cdi_cpu_flags} -Os -ffunction-sections -fdata-sections ${_cdi_static_defs}")
set(CMAKE_CXX_FLAGS_INIT
    "${_cdi_cpu_flags} -Os -ffunction-sections -fdata-sections ${_cdi_static_defs}")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "-static -Wl,--gc-sections -Wl,--no-export-dynamic")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-static")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-static")

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "MinSizeRel" CACHE STRING "Build type" FORCE)
endif()
