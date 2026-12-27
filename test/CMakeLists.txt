cmake_minimum_required(VERSION 3.10)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# C++ standard can be selected with -DCMAKE_CXX_STANDARD=11|14|17|20|23|26
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 11)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

message(STATUS "clipp tests: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}, "
               "C++${CMAKE_CXX_STANDARD}, ${CMAKE_BUILD_TYPE}")


# all tests are contained in one executable
# main.cpp contains the implementation of Catch2
# new test files must be added here
add_executable(clipp_tests
  main.cpp
  actions_test.cpp
  alternative_commands_test.cpp
  alternative_groups_test.cpp
  alternative_options_test.cpp
  alternative_required_test.cpp
  blocking_test01.cpp
  blocking_test02.cpp
  blocking_test03.cpp
  blocking_test04.cpp
  blocking_test05.cpp
  blocking_test06.cpp
  blocking_test07.cpp
  blocking_test08.cpp
  blocking_test09.cpp
  blocking_test10.cpp
  doc_options_test.cpp
  documentation_test.cpp
  empty_args_test.cpp
  flag_affixes_test.cpp
  flag_param_factories_test.cpp
  joined_flags_test1.cpp
  joined_flags_test2.cpp
  joined_flags_test3.cpp
  joined_flags_test4.cpp
  joined_flags_test5.cpp
  joined_flags_test6.cpp
  joined_params_test1.cpp
  joined_params_test2.cpp
  joined_sequence_test.cpp
  large_interface_test.cpp
  mixed_params_test.cpp
  nesting_test.cpp
  nocase_test.cpp
  optional_test.cpp
  options_test.cpp
  parse_overloads_test.cpp
  parsing_result_test.cpp
  positional_values_test.cpp
  prefix_free_test.cpp
  prefix_test.cpp
  regressions_test.cpp
  repeat_count_test.cpp
  repeatability_test.cpp
  repeatable_alternatives_test.cpp
  required_params_test1.cpp
  required_params_test2.cpp
  string_tools_test.cpp
  target_actions_test.cpp
  text_formatting_test.cpp
  usage_lines_test.cpp
  values_conversion_test.cpp
  values_filter_test.cpp
  values_sequencing_test.cpp
  windows_macros_test.cpp
)
target_link_libraries(clipp_tests PRIVATE ${PROJECT_NAME}::${PROJECT_NAME})


# warnings
if(MSVC)
  target_compile_options(clipp_tests PRIVATE
    /W4         # high warning level
    /utf-8      # some test files contain non-ASCII string literals
    /bigobj
    /permissive-
    /wd4913     # overloaded comma operator is not used in standard library
    /wd5311     # deprecated syntax of user-defined literals in Catch2
  )
else()
  target_compile_options(clipp_tests PRIVATE
    -Wall -Wextra -Wpedantic
    -Wcast-align -Wcast-qual
    -Wconversion
    -Wctor-dtor-privacy
    -Wdisabled-optimization
    -Wdouble-promotion
    -Wformat=2
    -Winit-self
    -Wmissing-include-dirs
    -Wold-style-cast
    -Woverloaded-virtual
    -Wredundant-decls
    -Wshadow
    -Wstrict-aliasing=1
    -Wstrict-overflow=2
    -Wswitch-default
    -Wundef
  )
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(clipp_tests PRIVATE
      -Wlogical-op
      -Wstrict-null-sentinel
      -Wuseless-cast
    )
  endif()
endif()

option(CLIPP_WARNINGS_AS_ERRORS "Treat compiler warnings in tests as errors" OFF)
if(CLIPP_WARNINGS_AS_ERRORS)
  target_compile_options(clipp_tests PRIVATE $<IF:$<BOOL:${MSVC}>,/WX,-Werror>)
endif()


# register each test case with CTest
include(catch2/Catch.cmake)
# (failed runtime checks of MSVC debug builds can block a test forever)
catch_discover_tests(clipp_tests PROPERTIES TIMEOUT 60)
