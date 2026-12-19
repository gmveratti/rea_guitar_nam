cmake_minimum_required(VERSION 3.22)
project(vttrig_dsp VERSION 1.0.0 LANGUAGES CXX)

add_library(vttrig_dsp INTERFACE)
target_include_directories(vttrig_dsp INTERFACE
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(vttrig_dsp INTERFACE cxx_std_20)

option(VTTRIG_DSP_BUILD_TESTS "Build vttrig_dsp unit tests and benchmarks" ON)

if(VTTRIG_DSP_BUILD_TESTS)
  include(CTest)
  add_executable(vttrig_dsp_tests tests/vttrig_dsp_tests.cpp)
  target_link_libraries(vttrig_dsp_tests PRIVATE vttrig_dsp)
  if(MSVC)
    target_compile_options(vttrig_dsp_tests PRIVATE /W4 /O2)
  else()
    target_compile_options(vttrig_dsp_tests PRIVATE -Wall -Wextra -Wpedantic -O3)
  endif()
  add_test(NAME vttrig_dsp_all_pedals COMMAND vttrig_dsp_tests)

  add_executable(vttrig_gear_catalog_tests tests/gear_catalog_tests.cpp)
  target_link_libraries(vttrig_gear_catalog_tests PRIVATE vttrig_dsp)
  if(MSVC)
    target_compile_options(vttrig_gear_catalog_tests PRIVATE /W4 /O2)
  else()
    target_compile_options(vttrig_gear_catalog_tests PRIVATE -Wall -Wextra -Wpedantic -O3)
  endif()
  add_test(NAME vttrig_gear_catalog COMMAND vttrig_gear_catalog_tests)

  add_executable(vttrig_dsp_bench tests/vttrig_dsp_bench.cpp)
  target_link_libraries(vttrig_dsp_bench PRIVATE vttrig_dsp)
  if(MSVC)
    target_compile_options(vttrig_dsp_bench PRIVATE /W4 /O2)
  else()
    target_compile_options(vttrig_dsp_bench PRIVATE -Wall -Wextra -Wpedantic -O3)
  endif()
endif()
