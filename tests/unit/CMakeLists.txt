add_executable(cdi_unit_tests
    test_main.cpp
    test_smart.cpp
)

# fixtures 头文件与 cdi 公共头；core target 尚未落地时 cmake 配置由 infra 的骨架保证。
target_include_directories(cdi_unit_tests PRIVATE
    "${CMAKE_SOURCE_DIR}/tests/fixtures"
    "${CMAKE_SOURCE_DIR}/tests/unit"
    "${CMAKE_SOURCE_DIR}/linux/core/include"
)

target_link_libraries(cdi_unit_tests PRIVATE cdi_core)

add_test(NAME cdi_unit COMMAND cdi_unit_tests)
