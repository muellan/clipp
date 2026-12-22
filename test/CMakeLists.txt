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
file(GLOB CLIPP_TEST_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/*_test[0-9]*.cpp
)
add_executable(clipp_tests main.cpp ${CLIPP_TEST_SOURCES})
target_link_libraries(clipp_tests PRIVATE ${PROJECT_NAME}::${PROJECT_NAME})


# warnings
if(MSVC)
  target_compile_options(clipp_tests PRIVATE
    /W4         # high warning level
    /utf-8      # some test files contain non-ASCII string literals
    /bigobj
    /permissive-
  )
else()
  target_compile_options(clipp_tests PRIVATE
    -Wall -Wextra -Wpedantic
    -Wcast-align -Wcast-qual
    -Wconversion -Wno-sign-conversion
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
catch_discover_tests(clipp_tests)
