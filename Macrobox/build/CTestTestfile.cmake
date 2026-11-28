# CMake generated Testfile for 
# Source directory: D:/ARDUINO/Macrobox
# Build directory: D:/ARDUINO/Macrobox/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(PhotocalcTests "D:/ARDUINO/Macrobox/build/Debug/macrobox_tests.exe")
  set_tests_properties(PhotocalcTests PROPERTIES  _BACKTRACE_TRIPLES "D:/ARDUINO/Macrobox/CMakeLists.txt;23;add_test;D:/ARDUINO/Macrobox/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(PhotocalcTests "D:/ARDUINO/Macrobox/build/Release/macrobox_tests.exe")
  set_tests_properties(PhotocalcTests PROPERTIES  _BACKTRACE_TRIPLES "D:/ARDUINO/Macrobox/CMakeLists.txt;23;add_test;D:/ARDUINO/Macrobox/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(PhotocalcTests "D:/ARDUINO/Macrobox/build/MinSizeRel/macrobox_tests.exe")
  set_tests_properties(PhotocalcTests PROPERTIES  _BACKTRACE_TRIPLES "D:/ARDUINO/Macrobox/CMakeLists.txt;23;add_test;D:/ARDUINO/Macrobox/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(PhotocalcTests "D:/ARDUINO/Macrobox/build/RelWithDebInfo/macrobox_tests.exe")
  set_tests_properties(PhotocalcTests PROPERTIES  _BACKTRACE_TRIPLES "D:/ARDUINO/Macrobox/CMakeLists.txt;23;add_test;D:/ARDUINO/Macrobox/CMakeLists.txt;0;")
else()
  add_test(PhotocalcTests NOT_AVAILABLE)
endif()
