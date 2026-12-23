# The test of the rehearsal DLL (mlert.dll): a program and a plugin DLL that
# both link it, so the classes that one registers are found by the other.
#
# It is built apart from the other tests, which define MLE_NOT_RUNTIME_DLL and
# link the static library.

set(dll_lib ${root}/lib64/rehearsal/mlert)

# The DLL is made in Release only by the CI build (there are no Debug DLL
# flavors of mlutil and DWP), so each configuration is built if it is there.
set(configs "")
if (EXISTS ${dll_lib}d.lib)
  list(APPEND configs Debug)
endif()
if (EXISTS ${dll_lib}.lib)
  list(APPEND configs Release)
endif()
if (MLERT_REQUIRE_DLL_TEST AND NOT "Release" IN_LIST configs)
  message(FATAL_ERROR "Could not find the rehearsal DLL: ${dll_lib}.lib")
endif()
if (NOT configs)
  message(STATUS "No rehearsal DLL in ${root}/lib64/rehearsal: it is not tested")
  return()
endif()
message(STATUS "Testing the rehearsal DLL in ${configs}")

# The definitions of a module that uses the DLL.
add_compile_definitions(
  _WINDOWS
  NOMINMAX
  WIN32_LEAN_AND_MEAN
  MLE_REHEARSAL
  MLE_DIGITAL_WORKPRINT
  MLE_RUNTIME_DLL
  MLE_DWP_DLL
  MLE_NOT_UTIL_DLL
  MLE_NOT_MATH_DLL
  ML_FIXED_POINT=0
  ML_MATH_DEBUG=$<IF:$<CONFIG:Debug>,1,0>
  $<$<CONFIG:Debug>:MLE_DEBUG>)
add_compile_options(/utf-8 /EHsc)
include_directories(${root}/include/rehearsal ${root}/include)

set(libraries "")
foreach(lib mlert DWP mlmath mlutil)
  list(APPEND libraries ${root}/lib64/rehearsal/${lib}$<$<CONFIG:Debug>:d>.lib)
endforeach()

add_library(dllPlugin MODULE plugin.cxx)
target_link_libraries(dllPlugin PRIVATE ${libraries})

add_executable(dllPluginHost testPluginDll.cxx)
target_compile_definitions(dllPluginHost PRIVATE
  MLERT_PLUGIN_DLL="$<TARGET_FILE:dllPlugin>")
target_link_libraries(dllPluginHost PRIVATE ${libraries} GTest::gtest_main)
add_dependencies(dllPluginHost dllPlugin)

foreach(config Debug Release)
  if (NOT config IN_LIST configs)
    string(TOUPPER ${config} upper)
    set_target_properties(dllPlugin dllPluginHost PROPERTIES
      EXCLUDE_FROM_DEFAULT_BUILD_${upper} TRUE)
  endif()
endforeach()

add_test(NAME rehearsal-dll-plugin COMMAND dllPluginHost
  CONFIGURATIONS ${configs})
set_tests_properties(rehearsal-dll-plugin PROPERTIES
  TIMEOUT 60
  ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${root}/bin64/rehearsal")
