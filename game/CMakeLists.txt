# gamecore/CMakeLists.txt — CMake equivalent of gamecore/Makefile (docs/041).
#   cmake -S gamecore -B /tmp/gc-cmake && cmake --build /tmp/gc-cmake && ctest --test-dir /tmp/gc-cmake
# Builds static libgamecore from gamecore/<subsystem>/*.c (excluding test_*.c
# and files that define main), and registers every <subsystem>/test.sh as a
# ctest test. Subsystems that don't exist yet are simply absent.
cmake_minimum_required(VERSION 3.13)
project(gamecore C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

file(GLOB GC_ALL_C CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*/*.c")
set(GC_SRCS "")
foreach(f ${GC_ALL_C})
  get_filename_component(n "${f}" NAME)
  if(n MATCHES "^test_")
    continue()
  endif()
  file(STRINGS "${f}" has_main REGEX "^[ \t]*int[ \t]+main[ \t]*[(]")
  if(has_main)
    continue()
  endif()
  list(APPEND GC_SRCS "${f}")
endforeach()

add_library(gamecore STATIC ${GC_SRCS})
target_include_directories(gamecore PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/core")
# MIPS FPU has no FMA: keep single-precision rounding identical to the ROM.
target_compile_options(gamecore PRIVATE -ffp-contract=off -Wall -Wextra
  -Wno-unused-parameter -Wno-unused-but-set-variable)
find_library(GC_LIBM m)
if(GC_LIBM)
  target_link_libraries(gamecore PUBLIC ${GC_LIBM})
endif()

enable_testing()
file(GLOB GC_TESTS "${CMAKE_CURRENT_SOURCE_DIR}/*/test.sh")
foreach(t ${GC_TESTS})
  get_filename_component(d "${t}" DIRECTORY)
  get_filename_component(sub "${d}" NAME)
  add_test(NAME ${sub} COMMAND sh "${t}")
  set_tests_properties(${sub} PROPERTIES
    ENVIRONMENT "GC_BUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}/tests")
endforeach()
