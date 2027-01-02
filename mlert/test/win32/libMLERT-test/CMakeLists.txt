# Unit tests of the Magic Lantern Runtime Engine libraries for Windows 11, built
# with Visual Studio 2022 or later. The tests are the ones in
# ../../linux/libMLERT-test. See README.md for how to build and run them.

cmake_minimum_required(VERSION 3.22 FATAL_ERROR)

project(libMLERT-test VERSION 1.0.0 LANGUAGES CXX)

if (NOT WIN32 OR NOT MSVC)
  message(FATAL_ERROR
    "This build is for Windows. The Linux build is in ../../linux/libMLERT-test.")
endif()
if (NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "libmlert is tested for x64. Configure with -A x64.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)

# The static libraries link the C runtime statically. The tests must use the
# same one.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The library flavor to test. Windows has no inventor flavor. The runtime
# flavor is the mlert of mlert_win32 (lib64\runtime\cdecl), and the rehearsal
# flavor is the static mlert of mlert_tools (lib64\tools), which has the same
# sources as the rehearsal DLL.
set(MLERT_FLAVOR "runtime" CACHE STRING "Library to test: runtime or rehearsal")
set_property(CACHE MLERT_FLAVOR PROPERTY STRINGS runtime rehearsal)
if (NOT MLERT_FLAVOR MATCHES "^(runtime|rehearsal)$")
  message(FATAL_ERROR "MLERT_FLAVOR must be runtime or rehearsal")
endif()
message(STATUS "Testing the ${MLERT_FLAVOR} library")

set(MLE_ROOT "$ENV{MLE_ROOT}" CACHE PATH "The Magic Lantern installation to test")
file(TO_CMAKE_PATH "${MLE_ROOT}" root)
if (MLERT_FLAVOR STREQUAL "runtime")
  set(MLERT_LIB_DIR ${root}/lib64/runtime/cdecl)
  set(MLERT_LIBS playprint)
else()
  set(MLERT_LIB_DIR ${root}/lib64/tools)
  set(MLERT_LIBS DWP DWPModel DWPBase DWPType)
endif()
# mlmath and mlutil are the static libraries: the ones in lib64\\runtime\\cdecl
# are the import libraries of DLLs.
set(MLE_STATIC_DIR ${root}/lib64/tools)
if (NOT EXISTS ${MLERT_LIB_DIR}/mlert.lib AND NOT EXISTS ${MLERT_LIB_DIR}/mlertd.lib)
  message(FATAL_ERROR
    "Could not find libmlert in '${MLERT_LIB_DIR}'. Set MLE_ROOT, and build "
    "mlert\\win32\\build\\msvc17\\mlert.sln first (see README.md).")
endif()
message(STATUS "Using libmlert in ${MLERT_LIB_DIR}")

# Debug libraries end in "d".
set(MLERT_LIBRARIES "")
foreach(lib mlert ${MLERT_LIBS})
  list(APPEND MLERT_LIBRARIES ${MLERT_LIB_DIR}/${lib}$<$<CONFIG:Debug>:d>.lib)
endforeach()
foreach(lib mlmath mlutil)
  list(APPEND MLERT_LIBRARIES ${MLE_STATIC_DIR}/${lib}$<$<CONFIG:Debug>:d>.lib)
endforeach()

include(FetchContent)
set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.17.0
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Before the definitions below, which are for the static libraries.
if (MLERT_FLAVOR STREQUAL "rehearsal")
  add_subdirectory(dll)
endif()

set(TEST_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../linux/libMLERT-test)
cmake_path(NORMAL_PATH TEST_DIR)

# The compiler macro definitions must match the library build: MLE_DEBUG
# changes the layout of some of its classes, and the flavor macros select the
# code that the headers declare.
add_compile_definitions(
  _WINDOWS
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  MLE_NOT_DWP_DLL
  MLE_NOT_RUNTIME_DLL
  MLE_INTERNAL
  ML_FIXED_POINT=0
  $<$<CONFIG:Debug>:MLE_DEBUG>
  $<$<CONFIG:Debug>:DEBUG>)
if (MLERT_FLAVOR STREQUAL "runtime")
  add_compile_definitions(MLE_DIGITAL_PLAYPRINT ML_MATH_DEBUG=0)
else()
  # As mlmathd and the Debug mlert of mlert_tools are built: MlScalar is a class.
  add_compile_definitions(MLE_REHEARSAL MLE_DIGITAL_WORKPRINT
    ML_MATH_DEBUG=$<IF:$<CONFIG:Debug>,1,0>)
endif()
add_compile_options(/utf-8 /EHsc)

# The platform header of the flavor comes first.
include_directories(
  compat
  ${TEST_DIR}/include
  ${TEST_DIR}/libmlerttest
  ${root}/include/${MLERT_FLAVOR}
  ${root}/include)

set(MLERT_COMMON_TESTS
  libmlerttest/libmlerttest.cxx
  libmlerttest/fixtures.cxx
  libmlerttest/titleLoader.cxx
  libmlerttest/testLoader.cxx
  libmlerttest/testInfrastructure.cxx
  libmlerttest/testMleScheduler.cxx
  libmlerttest/testMleEventDispatcher.cxx
  libmlerttest/testMlePtrArray.cxx
  libmlerttest/testMlePtrContainer.cxx
  libmlerttest/testMlePtrDict.cxx
  libmlerttest/testMlePq.cxx
  libmlerttest/testMleSchedulerBehavior.cxx
  libmlerttest/testMleSchedulerThreads.cxx
  libmlerttest/testMleTask.cxx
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
  libmlerttest/test3dChar.cxx
  libmlerttest/testMleEvent.cxx)
if (MLERT_FLAVOR STREQUAL "runtime")
  set(MLERT_FLAVOR_DIR libmlerttest/runtime)
  set(MLERT_TITLE_SUBDIR runtime)
  set(MLERT_FLAVOR_TESTS
    libmlerttest/runtime/TestActor.cxx
    libmlerttest/runtime/testMleActor.cxx
    libmlerttest/runtime/testActorGC.cxx
    libmlerttest/runtime/testLoadPlayprint.cxx
    libmlerttest/runtime/testDamagedPlayprint.cxx
    libmlerttest/runtime/testLoadMediaRef.cxx
    title/runtime/mltables.cxx
    title/runtime/toc.cxx)
  set(MLERT_DSO_LIBS DsoClass DsoLibClass DsoNoInit)
  set(MLERT_FUZZ_SEEDS_DIR ${TEST_DIR}/fuzz/seeds/runtime)
else()
  set(MLERT_FLAVOR_DIR libmlerttest/rehearsal)
  set(MLERT_TITLE_SUBDIR workprint)
  set(MLERT_FLAVOR_TESTS
    libmlerttest/rehearsal/TestActor.cxx
    libmlerttest/rehearsal/TestActorClass.cxx
    libmlerttest/rehearsal/testMleActor.cxx
    libmlerttest/rehearsal/testMleActorClass.cxx
    libmlerttest/rehearsal/testClassRegistries.cxx
    libmlerttest/testLoadWorkprint.cxx)
  set(MLERT_DSO_LIBS DsoClass DsoLibClass DsoNoInit DsoActor)
  set(MLERT_FUZZ_SEEDS_DIR ${TEST_DIR}/fuzz/seeds/workprint)
endif()
list(TRANSFORM MLERT_COMMON_TESTS PREPEND ${TEST_DIR}/)
list(TRANSFORM MLERT_FLAVOR_TESTS PREPEND ${TEST_DIR}/)

set(MLERT_DSO_DIR ${CMAKE_CURRENT_BINARY_DIR}/dso)

# The tests, shared by the test runner and the fuzz replay. On Linux they are
# in a shared library, libmlerttest; here they are compiled into each program.
add_library(mlerttest OBJECT ${MLERT_COMMON_TESTS} ${MLERT_FLAVOR_TESTS}
  compat/testSupportWin32.cxx)
target_include_directories(mlerttest PRIVATE ${TEST_DIR}/${MLERT_FLAVOR_DIR})
target_compile_definitions(mlerttest PRIVATE
  MLERT_TITLE_DIR="${TEST_DIR}/title/${MLERT_TITLE_SUBDIR}"
  MLERT_DSO_DIR="${MLERT_DSO_DIR}/$<CONFIG>")
# /FI: the Windows names of what the test sources use from Linux.
target_compile_options(mlerttest PRIVATE /bigobj
  "/FI${CMAKE_CURRENT_SOURCE_DIR}/compat/win32Test.h")
target_link_libraries(mlerttest PUBLIC GTest::gtest)

# The unit test runner. It exports its symbols: the libraries that mlLoadDSO
# loads in the tests resolve theirs in it, as they do on Linux.
add_executable(exampleProgram ${TEST_DIR}/exampleProgram/exampleProgram.cxx)
set_target_properties(exampleProgram PROPERTIES
  ENABLE_EXPORTS ON
  WINDOWS_EXPORT_ALL_SYMBOLS ON)
# The stack of a program on Linux, for the tests of code that recurses (the
# MleNotifier walks the watchers of a key by recursion).
target_link_options(exampleProgram PRIVATE /STACK:8388608)
target_link_libraries(exampleProgram PRIVATE
  mlerttest ${MLERT_LIBRARIES} psapi user32 gdi32 GTest::gtest)

# DsoActor derives from MleActor, so it needs these from the static mlert of the
# program: the registry of classes must be the one of the program. A .lib is not
# exported by WINDOWS_EXPORT_ALL_SYMBOLS, so they are named.
if (MLERT_FLAVOR STREQUAL "rehearsal")
  foreach(symbol
      "??0MleActor@@QEAA@XZ"
      "??0MleActorClass@@QEAA@PEBDP6APEAVMleActor@@XZ0@Z"
      "??1MleActor@@UEAA@XZ"
      "??2MleActor@@SAPEAX_K@Z"
      "??2MleActorClass@@SAPEAX_K@Z"
      "??3MleActor@@SAXPEAX@Z"
      "??3MleActorClass@@SAXPEAX@Z"
      "?attachRole@MleActor@@MEAAXPEAVMleRole@@@Z"
      "?getPropDataset@MleActor@@UEAAGPEBDPEAX@Z"
      "?getPropNames@MleActor@@UEBAPEAVMlePtrArray@@PEBD@Z"
      "?getTransform@MleActor@@UEAAXAEAVMlTransform@@@Z"
      "?hasTransform@MleActor@@UEAAHXZ"
      "?init@MleActor@@UEAAXXZ"
      "?initClass@MleActor@@SAXXZ"
      "?isa@MleActor@@UEBAHPEBD@Z"
      "?registerInstance@MleActor@@UEAAXPEBD@Z"
      "?removeRole@MleActor@@MEAAXXZ"
      "?resolveEdit@MleActor@@UEAAXPEBD@Z"
      "?setName@MleActor@@UEAAXPEAD@Z"
      "?setPropDataset@MleActor@@UEAAGPEBDPEAX@Z"
      "?setTransform@MleActor@@UEAAHAEAVMlTransform@@@Z"
      "?unregisterInstance@MleActor@@UEAAXXZ")
    target_link_options(exampleProgram PRIVATE "/EXPORT:${symbol}")
  endforeach()
endif()

# The libraries that mlLoadDSO loads in the tests. They are built in dso\,
# which is not on the default search path.
foreach(dso ${MLERT_DSO_LIBS})
  add_library(${dso} MODULE ${TEST_DIR}/dso/${dso}.cxx)
  set_target_properties(${dso} PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS ON
    LIBRARY_OUTPUT_DIRECTORY ${MLERT_DSO_DIR}/$<CONFIG>)
  target_link_libraries(${dso} PRIVATE exampleProgram)
endforeach()
add_dependencies(exampleProgram mlerttest)

# The fuzz target of the loaders, with the driver that replays the seeds.
add_executable(fuzzMlertLoad
  ${TEST_DIR}/fuzz/fuzzMlertLoad.cxx
  ${TEST_DIR}/fuzz/standaloneDriver.cxx)
target_include_directories(fuzzMlertLoad PRIVATE ${TEST_DIR}/${MLERT_FLAVOR_DIR})
target_compile_options(fuzzMlertLoad PRIVATE
  "/FI${CMAKE_CURRENT_SOURCE_DIR}/compat/win32Test.h")
target_link_libraries(fuzzMlertLoad
  mlerttest ${MLERT_LIBRARIES} psapi user32 gdi32 GTest::gtest)

# Register each test with ctest, so a failure is reported for the test that
# failed and tests can be selected with "ctest -R".
include(GoogleTest)
gtest_discover_tests(exampleProgram
  PROPERTIES TIMEOUT 600
  DISCOVERY_TIMEOUT 30)

file(GLOB FUZZ_SEEDS ${MLERT_FUZZ_SEEDS_DIR}/*)
list(SORT FUZZ_SEEDS)
add_test(NAME fuzz-replay COMMAND fuzzMlertLoad ${FUZZ_SEEDS})
set(MLERT_FUZZ_TESTS fuzz-replay)
if (NOT MLERT_FLAVOR STREQUAL "runtime")
  add_test(NAME fuzz-mutate COMMAND fuzzMlertLoad -mutate=3000 -seed=1 ${FUZZ_SEEDS})
  list(APPEND MLERT_FUZZ_TESTS fuzz-mutate)
endif()
set_tests_properties(${MLERT_FUZZ_TESTS} PROPERTIES TIMEOUT 600)
