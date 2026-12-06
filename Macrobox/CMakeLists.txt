cmake_minimum_required(VERSION 3.16)
project(MacroboxTests LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

add_executable(macrobox_tests
    tests/test_photocalc.cpp
    src/classes/Photocalc/Photocalc.cpp
)

target_include_directories(macrobox_tests PRIVATE
    tests
    src/classes/Photocalc
    src/classes/AppGlobal
)

set_target_properties(macrobox_tests PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
)

add_test(NAME PhotocalcTests COMMAND macrobox_tests)

if(CMAKE_CONFIGURATION_TYPES)
    set(TEST_CONFIG_ARG "-C" "$<CONFIG>")
else()
    set(TEST_CONFIG_ARG "")
endif()

add_custom_target(run_tests ALL
    COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${CMAKE_BINARY_DIR}"
            --output-on-failure ${TEST_CONFIG_ARG}
    DEPENDS macrobox_tests
)
