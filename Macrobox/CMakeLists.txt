cmake_minimum_required(VERSION 3.16)
project(MacroboxTests LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

add_executable(macrobox_tests
    tests/test_photocalc.cpp
    src/classes/Photocalc/Photocalc.cpp
)

target_include_directories(macrobox_tests PRIVATE
    src/classes/Photocalc
    src/classes/AppGlobal
)

set_target_properties(macrobox_tests PROPERTIES
    CXX_STANDARD 11
    CXX_STANDARD_REQUIRED ON
)

add_test(NAME PhotocalcTests COMMAND macrobox_tests)
