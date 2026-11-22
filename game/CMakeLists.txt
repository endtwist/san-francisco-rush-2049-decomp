# game/CMakeLists.txt — CMake equivalent of game/Makefile.
#   cmake -S gamecore -B /tmp/gc-cmake && cmake --build /tmp/gc-cmake && ctest --test-dir /tmp/gc-cmake
# Builds static libgamecore from gamecore/<subsystem>/*.c (excluding test_*.c
# and files that define main), and registers every <subsystem>/test.sh as a
# ctest test. Subsystems that don't exist yet are simply absent.
cmake_minimum_required(VERSION 3.13)
project(gamecore C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# the library's sources: lib.mk (LIB_SRCS, tree-relative, one per line), the list the Makefile uses (:
# the subsystem directories also hold the ported functions, so this is no longer a glob)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/lib.mk")
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/lib.mk" GC_LIB_LINES REGEX "^  [^ ]+\\.c")
set(GC_SRCS "")
foreach(l ${GC_LIB_LINES})
  string(REGEX REPLACE "^  ([^ ]+\\.c).*$" "\\1" f "${l}")
  list(APPEND GC_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
endforeach()

add_library(gamecore STATIC ${GC_SRCS})
target_include_directories(gamecore PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/core" "${CMAKE_CURRENT_SOURCE_DIR}/runtime")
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
