# COPYRIGHT_BEGIN
#
# The MIT License (MIT)
#
# Copyright (c) 2026 Wizzer Works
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

# Stop if cmake version is below 3.15 (for "cmake --install")
cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

# Project name
project(mlert VERSION 1.0.0 LANGUAGES NONE)

include(ExternalProject)

# Each flavor is built as a CMake project of its own, in a subdirectory of the
# build directory. They cannot be added with add_subdirectory() because they
# define targets with the same names.
set(MLERT_FLAVORS inventor rehearsal runtime)
set(inventor_SOURCE inventor)
set(rehearsal_SOURCE rehearsal)
set(runtime_SOURCE runtime)
set(gtk_SOURCE gtk/runtime)

# The gtk flavor is built only where its packages are installed.
find_package(PkgConfig QUIET)
if(PKG_CONFIG_FOUND)
  pkg_check_modules(MLERT_GTK QUIET gtk+-2.0 gtkgl-2.0)
endif()
if(MLERT_GTK_FOUND)
  list(APPEND MLERT_FLAVORS gtk)
else()
  message(STATUS "Skipping the gtk flavor: gtk+-2.0 or gtkgl-2.0 was not found")
endif()

add_custom_target("uninstall" COMMENT "Uninstall installed files")

foreach(flavor IN LISTS MLERT_FLAVORS)
  set(flavor_build ${CMAKE_CURRENT_BINARY_DIR}/${flavor})

  ExternalProject_Add(
    ${flavor}
    SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${${flavor}_SOURCE}
    BINARY_DIR ${flavor_build}
    CMAKE_ARGS
      -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
      -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
      -DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH}
      -DCMAKE_EXPORT_COMPILE_COMMANDS=${CMAKE_EXPORT_COMPILE_COMMANDS}
    BUILD_ALWAYS ON
    INSTALL_COMMAND "")

  # Install the flavor with the "install" target, not as part of the build.
  install(CODE
    "execute_process(
       COMMAND \"${CMAKE_COMMAND}\" --install \"${flavor_build}\" --prefix \"\${CMAKE_INSTALL_PREFIX}\"
       RESULT_VARIABLE result)
     if(NOT result EQUAL 0)
       message(FATAL_ERROR \"Installing the ${flavor} flavor failed\")
     endif()")

  add_custom_command(
    TARGET "uninstall"
    POST_BUILD
    COMMENT "Uninstall the ${flavor} flavor"
    COMMAND ${CMAKE_COMMAND} --build ${flavor_build} --target uninstall)
endforeach()

# Generate the API reference from the public headers without building the libraries.
find_package(Doxygen QUIET COMPONENTS doxygen)
if(Doxygen_FOUND)
  add_custom_target(docs)

  # The flavors install different headers and expose different declarations.
  function(add_mlert_docs flavor platform)
    set(DOXYGEN_PROJECT_NAME "Magic Lantern Runtime Engine (${flavor})")
    set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/docs/${flavor}")
    set(DOXYGEN_QUIET YES)
    set(DOXYGEN_WARN_LOGFILE "${DOXYGEN_OUTPUT_DIRECTORY}/warnings.log")
    set(DOXYGEN_GENERATE_TREEVIEW YES)
    set(DOXYGEN_GENERATE_MAN YES)
    set(DOXYGEN_MAN_LINKS YES)
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
    set(DOXYGEN_MACRO_EXPANSION YES)
    set(DOXYGEN_EXPAND_ONLY_PREDEF YES)
    set(DOXYGEN_PREDEFINED __linux__ __cplusplus MLE_DEBUG ML_FIXED_POINT=0
        MLE_RUNTIME_API= MLE_DWP_API= ${ARGN})
    set(DOXYGEN_FILE_PATTERNS *.h *.dox)
    if(NOT flavor STREQUAL "rehearsal")
      set(DOXYGEN_EXCLUDE_PATTERNS */player.h)
    endif()

    doxygen_add_docs(docs-${flavor}
      common/doc/mainpage.dox
      common/src/foundation/mle
      common/src/input/mle
      ${platform}/include/mle
      WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/.."
      COMMENT "Generating the ${flavor} HTML and man pages")
    add_dependencies(docs docs-${flavor})
    set_property(DIRECTORY APPEND PROPERTY ADDITIONAL_CLEAN_FILES "${DOXYGEN_OUTPUT_DIRECTORY}")
  endfunction()

  add_mlert_docs(runtime linux MLE_DIGITAL_PLAYPRINT)
  add_mlert_docs(inventor rehearsal MLE_DIGITAL_WORKPRINT)
  add_mlert_docs(rehearsal rehearsal MLE_DIGITAL_WORKPRINT MLE_REHEARSAL)
endif()
