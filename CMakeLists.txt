cmake_minimum_required(VERSION 3.20)
project(DaewooDA2010X VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

function(enable_project_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endfunction()

add_library(da2010x_protocol STATIC src/da2010x_protocol.cpp)
target_include_directories(da2010x_protocol PUBLIC src)
target_compile_features(da2010x_protocol PUBLIC cxx_std_11)
set_target_properties(da2010x_protocol PROPERTIES
  CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
enable_project_warnings(da2010x_protocol)

add_library(daewoo_da2010x STATIC
  src/daewoo_da2010x.cpp
  src/transmission_backend.cpp)
target_link_libraries(daewoo_da2010x PUBLIC da2010x_protocol)
set_target_properties(daewoo_da2010x PROPERTIES
  CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
enable_project_warnings(daewoo_da2010x)

if(BUILD_TESTING)
  include(FetchContent)
  if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
  endif()
  set(INSTALL_GTEST OFF CACHE BOOL "Skip installing GoogleTest")
  set(BUILD_GMOCK OFF CACHE BOOL "Skip building unused GoogleMock targets")
  if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
  endif()
  FetchContent_Declare(
    googletest
    URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
  )
  FetchContent_MakeAvailable(googletest)

  add_executable(da2010x_tests
    tests/protocol_test.cpp
    tests/timing_test.cpp
    tests/configuration_test.cpp
    tests/transmission_test.cpp)
  target_link_libraries(da2010x_tests PRIVATE daewoo_da2010x GTest::gtest_main)
  enable_project_warnings(da2010x_tests)

  include(GoogleTest)
  gtest_discover_tests(da2010x_tests)

  add_executable(da2010x_esp32_tests
    tests/esp32_backend_test.cpp
    src/daewoo_da2010x.cpp
    src/irremote_backend.cpp
    src/transmission_backend.cpp)
  target_include_directories(da2010x_esp32_tests PRIVATE tests/esp32_stubs)
  target_compile_definitions(da2010x_esp32_tests PRIVATE ARDUINO ARDUINO_ARCH_ESP32)
  target_link_libraries(da2010x_esp32_tests PRIVATE da2010x_protocol GTest::gtest_main)
  enable_project_warnings(da2010x_esp32_tests)
  gtest_discover_tests(da2010x_esp32_tests)

  # Compile the sketches against a scripted Serial and the fake backend.
  add_executable(da2010x_example_tests
    tests/example_input_test.cpp
    src/daewoo_da2010x.cpp
    src/transmission_backend.cpp)
  target_include_directories(da2010x_example_tests PRIVATE tests/sketch_stubs)
  target_compile_definitions(da2010x_example_tests PRIVATE ARDUINO)
  target_link_libraries(da2010x_example_tests PRIVATE
    da2010x_protocol GTest::gtest_main)
  enable_project_warnings(da2010x_example_tests)
  gtest_discover_tests(da2010x_example_tests)
endif()
