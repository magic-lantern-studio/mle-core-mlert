# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2025 Wizzer Works
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.
#
#  For information concerning this header file, contact Mark S. Millard,
#  of Wizzer Works at msm@wizzerworks.com.
#
#  More information concerning Wizzer Works may be found at
#
#      http://www.wizzerworks.com
#
# COPYRIGHT_END

# Stop if cmake version is below 3.10
cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# Project name and enable C++ support
project(libMLERT-test VERSION 1.0.0 LANGUAGES CXX)

# Require C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The library flavor to test. The same common sources are built into three
# libraries: runtime (Digital Playprint), rehearsal and inventor (Digital
# Workprint). The tests of the shared code are built for each of them.
set(MLERT_FLAVOR "runtime" CACHE STRING "Library to test: runtime, rehearsal or inventor")
set_property(CACHE MLERT_FLAVOR PROPERTY STRINGS runtime rehearsal inventor)
if (NOT MLERT_FLAVOR MATCHES "^(runtime|rehearsal|inventor)$")
  message(FATAL_ERROR "MLERT_FLAVOR must be runtime, rehearsal or inventor")
endif()
message(STATUS "Testing the ${MLERT_FLAVOR} library")

# Check for Magic Lantern environment variables
if (DEFINED ENV{MLE_ROOT})
  message(STATUS "MLE_ROOT=" $ENV{MLE_ROOT})
else()
  message(STATUS "MLE_ROOT NOT SET")
  set(ENV{MLE_ROOT} "/opt/MagicLantern")
  message(STATUS "Using " $ENV{MLE_ROOT})
endif()

# Fail early if one of the required packages cannot be found. The tests are
# run against libmlert (in lib/<flavor>) and the libraries it needs, which
# must already be installed in $MLE_ROOT. A Debug build uses the Debug
# libraries (the name ends in "d"), the other builds the Release libraries.
find_package(GTest REQUIRED)
find_package(Threads REQUIRED)

set(MLERT_LIBS mlert)
if (MLERT_FLAVOR STREQUAL "runtime")
  list(APPEND MLERT_LIBS dpp playprint dwp mlmath mlutil)
else()
  list(APPEND MLERT_LIBS dwp mlmath mlutil)
endif()
foreach(lib ${MLERT_LIBS})
  string(TOUPPER ${lib} upper)
  if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(names ${lib}d ${lib})
  else()
    set(names ${lib} ${lib}d)
  endif()
  if (lib STREQUAL "mlert")
    set(hint $ENV{MLE_ROOT}/lib/${MLERT_FLAVOR})
  else()
    set(hint $ENV{MLE_ROOT}/lib)
  endif()
  find_library(${upper}_LIBRARY
    NAMES ${names}
    HINTS ${hint}
    NO_DEFAULT_PATH)
  if (NOT ${upper}_LIBRARY)
    message(FATAL_ERROR
      "Could not find lib${lib} in ${hint}. "
      "Install mle-core-util, mle-core-math, mle-core-dwp, mle-core-dpp and mle-core-mlert into MLE_ROOT first.")
  endif()
  message(STATUS "Using ${${upper}_LIBRARY}")
  list(APPEND MLERT_LIBRARIES ${${upper}_LIBRARY})
endforeach()

# The rehearsal library calls Xlib (XFlush, XReparentWindow).
set(MLERT_SYSTEM_LIBS)
if (MLERT_FLAVOR STREQUAL "rehearsal")
  find_package(X11 REQUIRED)
  list(APPEND MLERT_SYSTEM_LIBS X11::X11)
endif()

# Specify the compiler macro definitions. They must match the library build:
# MLE_DEBUG changes the layout of some of its classes, and the flavor
# macros select the code that the headers declare.
add_compile_definitions(
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_INTERNAL
  ML_MATH_DEBUG=0
  ML_FIXED_POINT=0
  $<$<CONFIG:Debug>:MLE_DEBUG>
  $<$<CONFIG:Debug>:DEBUG>)
if (MLERT_FLAVOR STREQUAL "runtime")
  add_compile_definitions(MLE_DIGITAL_PLAYPRINT)
elseif (MLERT_FLAVOR STREQUAL "rehearsal")
  add_compile_definitions(MLE_REHEARSAL MLE_DIGITAL_WORKPRINT)
else()
  add_compile_definitions(MLE_DIGITAL_WORKPRINT)
endif()

# The tests of the shared code, and the stand-in title with the tests that
# need its classes. The inventor library is built from the rehearsal sources
# (without MLE_REHEARSAL), so it uses the same tests and title as rehearsal.
# loadSet.cxx and loaddwp.cxx are linked into the title by libmlloaders; the
# tests build them from the source tree of this library.
get_filename_component(MLERT_SOURCE_DIR
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../common/src/foundation ABSOLUTE)

set(MLERT_COMMON_TESTS
  libmlerttest/libmlerttest.cxx
  libmlerttest/fixtures.cxx
  libmlerttest/testInfrastructure.cxx
  libmlerttest/testMleScheduler.cxx
  libmlerttest/testMleEventDispatcher.cxx
  libmlerttest/testMlePtrArray.cxx
  libmlerttest/testMlePtrContainer.cxx
  libmlerttest/testMlePtrDict.cxx
  libmlerttest/testMlePq.cxx
  libmlerttest/testMleSchedulerBehavior.cxx
  libmlerttest/testEventDispatcherBehavior.cxx
  libmlerttest/testNotifier.cxx
  libmlerttest/testMonitor.cxx
  libmlerttest/testObjectModel.cxx
  libmlerttest/testMleMediaRef.cxx
  libmlerttest/TestRole.cxx
  libmlerttest/TestSet.cxx
  libmlerttest/testMleDso.cxx
  libmlerttest/testKeyboardPolled.cxx
  libmlerttest/test3dAnim.cxx
  libmlerttest/test3dChar.cxx)
# The inventor library has no MleEvent.cxx.
if (NOT MLERT_FLAVOR STREQUAL "inventor")
  list(APPEND MLERT_COMMON_TESTS libmlerttest/testMleEvent.cxx)
endif()
if (MLERT_FLAVOR STREQUAL "runtime")
  set(MLERT_FLAVOR_DIR libmlerttest/runtime)
  set(MLERT_TITLE_SUBDIR runtime)
  set(MLERT_FLAVOR_TESTS
    libmlerttest/runtime/TestActor.cxx
    libmlerttest/runtime/testMleActor.cxx
    libmlerttest/runtime/testActorGC.cxx
    libmlerttest/runtime/testLoadPlayprint.cxx
    libmlerttest/runtime/testDamagedPlayprint.cxx
    title/runtime/mltables.cxx
    title/runtime/toc.cxx
    # mlLoadSet is in the loaders, in the source tree of this library.
    ${MLERT_SOURCE_DIR}/loadSet.cxx)
else()
  set(MLERT_FLAVOR_DIR libmlerttest/rehearsal)
  set(MLERT_TITLE_SUBDIR workprint)
  set(MLERT_FLAVOR_TESTS
    libmlerttest/rehearsal/TestActor.cxx
    libmlerttest/rehearsal/TestActorClass.cxx
    libmlerttest/rehearsal/testMleActor.cxx
    libmlerttest/rehearsal/testMleActorClass.cxx
    libmlerttest/rehearsal/testClassRegistries.cxx
    # The loaders of workprints (libmlloaders) are in the source tree.
    ${MLERT_SOURCE_DIR}/loadSet.cxx
    ${MLERT_SOURCE_DIR}/loaddwp.cxx)
  if (MLERT_FLAVOR STREQUAL "rehearsal")
    list(APPEND MLERT_FLAVOR_TESTS ${MLERT_SOURCE_DIR}/player.cxx)
    # player.h is not installed with the other headers: it is looked up last.
    set(MLERT_EXTRA_INCLUDES ${MLERT_SOURCE_DIR})
  endif()
  list(APPEND MLERT_FLAVOR_TESTS libmlerttest/testLoadWorkprint.cxx)
endif()

# The unit test library, libmlerttest. It is not linked against Google Test or
# the Magic Lantern libraries; the symbols are resolved by exampleProgram,
# which loads it.
add_library(mlerttest SHARED ${MLERT_COMMON_TESTS} ${MLERT_FLAVOR_TESTS})
target_include_directories(mlerttest PRIVATE
  include
  libmlerttest
  ${MLERT_FLAVOR_DIR}
  $ENV{MLE_ROOT}/include
  $<TARGET_PROPERTY:GTest::gtest,INTERFACE_INCLUDE_DIRECTORIES>
  ${MLERT_EXTRA_INCLUDES})

# The workprint and the golden playprints are in title.

target_compile_definitions(mlerttest PRIVATE
  MLERT_TITLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/title/${MLERT_TITLE_SUBDIR}")

# The libraries that mlLoadDSO loads in the tests. They are built in dso/,
# which is not on the default search path. Their undefined symbols are
# resolved by the program that loads them.
set(MLERT_DSO_DIR ${CMAKE_CURRENT_BINARY_DIR}/dso)
set(MLERT_DSO_LIBS DsoClass DsoLibClass DsoNoInit)
if (NOT MLERT_FLAVOR STREQUAL "runtime")
  list(APPEND MLERT_DSO_LIBS DsoActor)
endif()
foreach(dso ${MLERT_DSO_LIBS})
  add_library(${dso} MODULE dso/${dso}.cxx)
  target_include_directories(${dso} PRIVATE $ENV{MLE_ROOT}/include)
  set_target_properties(${dso} PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${MLERT_DSO_DIR})
endforeach()
set_target_properties(DsoLibClass PROPERTIES PREFIX "lib")
target_compile_definitions(mlerttest PRIVATE MLERT_DSO_DIR="${MLERT_DSO_DIR}")

# The unit test runner.
add_executable(exampleProgram exampleProgram/exampleProgram.cxx)
target_include_directories(exampleProgram PRIVATE include)
target_link_libraries(exampleProgram
  mlerttest
  ${MLERT_LIBRARIES}
  ${MLERT_SYSTEM_LIBS}
  GTest::gtest
  ${CMAKE_DL_LIBS}
  Threads::Threads)
add_dependencies(exampleProgram ${MLERT_DSO_LIBS})

# Register each test with ctest, so a failure is reported for the test that
# failed and tests can be selected with "ctest -R". The libraries are in
# $MLE_ROOT/lib/<flavor> and $MLE_ROOT/lib.
include(GoogleTest)
enable_testing()
gtest_discover_tests(exampleProgram
  DISCOVERY_TIMEOUT 30
  PROPERTIES ENVIRONMENT
    "MLE_ROOT=$ENV{MLE_ROOT};LD_LIBRARY_PATH=$ENV{MLE_ROOT}/lib/${MLERT_FLAVOR}:$ENV{MLE_ROOT}/lib")

# The fuzz target of the loaders: a playprint in the runtime flavor, and a
# workprint in the others (fuzz/fuzzMlertLoad.cxx). With -DMLERTTEST_LIBFUZZER=ON
# and clang it is a libFuzzer fuzzer; otherwise it is built with a driver that
# replays the files it is given (and can mutate them), and ctest replays the
# seeds of the flavor in fuzz/seeds through it.
option(MLERTTEST_LIBFUZZER "Build fuzzMlertLoad with libFuzzer (needs clang)" OFF)
if (MLERT_FLAVOR STREQUAL "runtime")
  set(MLERT_FUZZ_SEEDS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/seeds/runtime)
else()
  set(MLERT_FUZZ_SEEDS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/seeds/workprint)
endif()
add_executable(fuzzMlertLoad fuzz/fuzzMlertLoad.cxx)
target_include_directories(fuzzMlertLoad PRIVATE
  include
  libmlerttest
  ${MLERT_FLAVOR_DIR}
  $ENV{MLE_ROOT}/include
  ${MLERT_EXTRA_INCLUDES})
target_link_libraries(fuzzMlertLoad
  mlerttest
  ${MLERT_LIBRARIES}
  ${MLERT_SYSTEM_LIBS}
  GTest::gtest
  ${CMAKE_DL_LIBS}
  Threads::Threads)
if (MLERTTEST_LIBFUZZER)
  if (NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "MLERTTEST_LIBFUZZER needs clang (libFuzzer)")
  endif()
  target_compile_options(fuzzMlertLoad PRIVATE -fsanitize=fuzzer,address,undefined)
  target_link_options(fuzzMlertLoad PRIVATE -fsanitize=fuzzer,address,undefined)
else()
  target_sources(fuzzMlertLoad PRIVATE fuzz/standaloneDriver.cxx)
  file(GLOB FUZZ_SEEDS ${MLERT_FUZZ_SEEDS_DIR}/*)
  list(SORT FUZZ_SEEDS)
  add_test(NAME fuzz-replay COMMAND fuzzMlertLoad ${FUZZ_SEEDS})
  set(MLERT_FUZZ_TESTS fuzz-replay)
  # A changed playprint soon gives a property a value of another kind (a
  # string to an array, ...): the playprint and the title's table of
  # properties do not have the kind of a property, so the loader cannot check
  # it, and the setter of the property crashes. The playprint is only replayed.
  if (NOT MLERT_FLAVOR STREQUAL "runtime")
    add_test(NAME fuzz-mutate COMMAND fuzzMlertLoad -mutate=3000 -seed=1 ${FUZZ_SEEDS})
    list(APPEND MLERT_FUZZ_TESTS fuzz-mutate)
  endif()
  set_tests_properties(${MLERT_FUZZ_TESTS} PROPERTIES ENVIRONMENT
    "MLE_ROOT=$ENV{MLE_ROOT};LD_LIBRARY_PATH=$ENV{MLE_ROOT}/lib/${MLERT_FLAVOR}:$ENV{MLE_ROOT}/lib;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/fuzz/lsan.supp")
endif()
