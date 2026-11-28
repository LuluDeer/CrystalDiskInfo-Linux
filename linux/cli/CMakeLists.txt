add_executable(cdi_cli
    main.cpp
    formatters.cpp
)

# The public binary name is crystaldiskinfo-cli; the CMake target stays cdi_cli.
set_target_properties(cdi_cli PROPERTIES OUTPUT_NAME crystaldiskinfo-cli)

# cdi_core exports linux/core/include as a PUBLIC include directory, which
# provides <cdi/cdi.hpp>. No third-party JSON/argument-parsing dependency.
target_include_directories(cdi_cli PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(cdi_cli PRIVATE cdi_core)

install(TARGETS cdi_cli RUNTIME DESTINATION bin COMPONENT cli)
