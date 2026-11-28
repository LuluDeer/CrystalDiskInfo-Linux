add_library(cdi_core STATIC
    src/ata.cpp
    src/nvme.cpp
    src/enumerate.cpp
    src/health.cpp
    src/attribute_names.cpp
    src/collect.cpp
    src/internal.cpp
)

target_include_directories(cdi_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_BINARY_DIR}/generated
)

target_compile_features(cdi_core PUBLIC cxx_std_17)

# Large-file support must be consistent for cdi_core and all consumers.
target_compile_definitions(cdi_core PUBLIC _FILE_OFFSET_BITS=64)

# Only Linux system headers and the C++17 STL are used.
