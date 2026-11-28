cmake_minimum_required(VERSION 3.16)
project(CrystalDiskInfoLinux VERSION 0.1.11 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Single source of truth for the version shown by CLI, GUI and CPack.
configure_file(
    "${CMAKE_SOURCE_DIR}/linux/cmake/version.hpp.in"
    "${CMAKE_BINARY_DIR}/generated/cdi/version.hpp"
    @ONLY
)

option(CDI_BUILD_CLI       "Build the crystaldiskinfo-cli executable" ON)
option(CDI_BUILD_GUI       "Build the crystaldiskinfo GUI executable" OFF)
option(CDI_BUILD_TESTS     "Build unit tests" ON)
option(CDI_BUILD_PACKAGING "Enable CPack packaging targets" OFF)

# 上游 Windows/MFC 工程完全不参与构建；以下子目录在骨架阶段可能尚未创建。
if(EXISTS "${CMAKE_SOURCE_DIR}/linux/core/CMakeLists.txt")
    add_subdirectory(linux/core)
endif()

if(CDI_BUILD_CLI AND EXISTS "${CMAKE_SOURCE_DIR}/linux/cli/CMakeLists.txt")
    add_subdirectory(linux/cli)
endif()

if(CDI_BUILD_GUI AND EXISTS "${CMAKE_SOURCE_DIR}/linux/gui/CMakeLists.txt")
    add_subdirectory(linux/gui)
endif()

include("${CMAKE_SOURCE_DIR}/linux/cmake/Packaging.cmake" OPTIONAL)

if(CDI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
