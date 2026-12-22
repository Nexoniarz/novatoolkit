#
# Main CMakeLists.txt to build the NTK project using CMake (www.cmake.org)
# Originally written by Michael Surette
#
# Copyright 1998-2026 by Bill Spitzak and others.
#
# This library is free software. Distribution and use rights are outlined in
# the file "COPYING" which should have been included with this file.  If this
# file is missing or damaged, see the license at:
#
#     https://www.fltk.org/COPYING.php
#
# Please see the following page on how to report bugs and issues:
#
#     https://www.fltk.org/bugs.php
#

#######################################################################
# Set CMake minimum version first: must be set before `project()`
#######################################################################

# Minimum CMake version required by NTK 1.4

# Note 1: Linking against OBJECT libraries (nuid, test) requires
#         at least CMake 3.12.0
# Note 2: Used in nuid since 05/2023,
#         used for Windows (MSVC) shared lib builds much earlier
# Note 3: More modern CMake features require 3.13...3.15 (Nov 2023)

cmake_minimum_required(VERSION 3.15.0 FATAL_ERROR)

# Since CMake 3.4: enable symbol export from all executable targets
# cmake_policy(SET CMP0065 OLD)

#######################################################################
# define the NTK project and version
#######################################################################

# YY.MM.VV, and .PP only if it isn't 0. It is written in Enumerations.H only.
set(_version)
foreach(_part MAJOR MINOR RELEASE PATCH)
  file(STRINGS include/NTK/Enumerations.H _line REGEX "^#define NTK_${_part}_VERSION +[0-9]+")
  string(REGEX REPLACE "^.* ([0-9]+).*$" "\\1" _number "${_line}")
  if(_number LESS 10)
    set(_number "0${_number}")
  endif()
  if(NOT (_part STREQUAL "PATCH" AND _number EQUAL 0))
    list(APPEND _version ${_number})
  endif()
endforeach()
string(REPLACE ";" "." _version "${_version}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS include/NTK/Enumerations.H)

if(POLICY CMP0096)                               # keep the zeros: 26.12.01
  cmake_policy(SET CMP0096 NEW)
endif()
project(NTK VERSION ${_version})

if(WIN32)
  add_compile_definitions(NOMINMAX)              # else windows.h makes macros of min() and max()
endif()

#######################################################################
# include macro and function definitions for general usage
#######################################################################

include(cmake/n_debug_var.cmake)
include(cmake/n_debug_pkg.cmake)
include(cmake/n_add_library.cmake)

# right now we don't use compatibility functions
# include(cmake/compatibility.cmake)

if(0)
  n_debug_var(NTK_VERSION_MAJOR)
  n_debug_var(NTK_VERSION_MINOR)
  n_debug_var(NTK_VERSION_PATCH)
  n_debug_var(NTK_VERSION)
  n_debug_var(CMAKE_VERSION)
endif()

# Set NTK_VERSION in the cache so user projects can access it,
# for instance if NTK is built as a subproject (FetchContent)

set(NTK_VERSION ${NTK_VERSION} CACHE STRING "NTK version" FORCE)

#######################################################################
# basic setup
#######################################################################
include(cmake/setup.cmake)

#######################################################################
# check for headers, libraries and functions
#######################################################################
include(cmake/resources.cmake)

#######################################################################
# options
#######################################################################
include(cmake/options.cmake)

#######################################################################
# Disable automatic code signing on macOS when using Xcode.
# This *MUST* be done after including CMake/options.cmake.
# Users can still enable code signing if they have a valid certificate.
# Details about code signing are beyond the scope of this document.
#######################################################################
# FIXME: some of the conditions below may be redundant, and the code
# below should be improved in a later version.
#######################################################################

if(APPLE) # AND NOT NTK_BACKEND_X11 AND CMAKE_GENERATOR STREQUAL "Xcode")
  if(NOT DEFINED CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED)
    set(CMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED OFF CACHE BOOL
        "Allow Code Signing when using Xcode")
  endif()
endif()

#######################################################################
# print (debug) several build variables and options
#######################################################################

set(debug_build 0) # set to 1 to show debug info

if(debug_build)
  message("")
  message(STATUS "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt: set 'debug_build' to 0 to disable the following info:")
  n_debug_var(WIN32)
  n_debug_var(MINGW)
  n_debug_var(CYGWIN)
  n_debug_var(MSVC)
  n_debug_var(UNIX)
  n_debug_var(APPLE)
  n_debug_var(CMAKE_BUILD_TYPE)
  n_debug_var(CMAKE_SIZEOF_VOID_P)
  n_debug_var(NTK_OPTION_OPTIM)
  n_debug_var(CMAKE_C_FLAGS)
  n_debug_var(CMAKE_CXX_FLAGS)
  n_debug_var(CMAKE_EXE_LINKER_FLAGS)
  message(STATUS "${CMAKE_CURRENT_LIST_DIR}/CMakeLists.txt: end of debug_build info.")
endif(debug_build)

unset(debug_build)

#######################################################################
# Build a dummy ("empty") Cairo library for backwards compatibility.
# This should be removed in the next minor release after 1.4.x, likely
# in NTK 1.5.0.
#######################################################################

if(NTK_HAVE_CAIRO)
  add_subdirectory(src/cairo)
endif()

#######################################################################
# build the standard NTK libraries
#######################################################################

add_subdirectory(src)

#######################################################################
# MSVC only: build a special object library for shared libs
#######################################################################

# When linking programs against the shared NTK libraries we need to
# compile and link with n_call_main.c, but this must not be compiled
# with macro NTK_DLL, whereas all the other source file(s) *must* be
# compiled with macro NTK_DLL to link against the shared libs.
# The latter is ensured by CMake properties of the shared libraries.
#
# Solution: build an extra object library with just this one file and
# link all the "shared" executables additionally against this object
# library to resolve the symbol 'WinMain()'.
#
# The object library is called 'call_main' and is available for nuid,
# ntk-options, and all test programs that link against shared NTK
# libraries when using MSVC (Microsoft Visual Studio).
#
#  ;-)  I *love* Visual Studio  ;-)

if(NTK_BUILD_SHARED_LIBS AND MSVC)
  add_library(call_main OBJECT EXCLUDE_FROM_ALL src/n_call_main.c)
endif()

#######################################################################
# set CMAKE_INSTALL_RPATH for shared libraries on macOS before
# building executables. This assumes standard install locations like
#  - prefix/bin   executable (path part 2) or bundle (path part 3)
#  - prefix/lib   shared library
# These RPATH settings are effective when executables and shared libs
# are *installed*, they don't affect executables in the build folder.
# Affected executables (when linked against the shared NTK libs):
#  - nuid
#  - ntk-options
#  - test/* (e.g. games)
# Note: Path part 1 ("@loader_path") is used to find shared libraries
#       in the same folder as the executable file (everywhere).
#######################################################################

if(NTK_BUILD_SHARED_LIBS AND APPLE AND NOT NTK_BACKEND_X11)
  set(CMAKE_INSTALL_RPATH
      @loader_path
      @loader_path/../lib
      @loader_path/../../../../lib)
endif()

#######################################################################
# build nuid (optional)
#######################################################################

set(NTK_NUID_EXECUTABLE "")

if(NTK_BUILD_NUID)
  add_subdirectory(tools/nuid)
endif(NTK_BUILD_NUID)

# Set NTK_NUID_EXECUTABLE in the cache for user projects.
# This can be used if NTK has been built as a subproject.

set(NTK_NUID_EXECUTABLE
    "${NTK_NUID_EXECUTABLE}" CACHE STRING
    "NTK's 'nuid' executable")

#######################################################################
# build ntk-options
#######################################################################

if(NTK_BUILD_NTK_OPTIONS)
  add_subdirectory(tools/ntk-options)
endif(NTK_BUILD_NTK_OPTIONS)

# ntk-theme: NTK's colours for GTK and Qt apps. ntk-port: changes FLTK's names to NTK's
if(NTK_BUILD_NTK_OPTIONS AND NOT CMAKE_CROSSCOMPILING)
  add_subdirectory(tools/ntk-theme)
  add_subdirectory(tools/ntk-port)
endif()

#######################################################################
# variables shared by export and install
# export.cmake creates configuration files for direct use in a built but uninstalled NTK
# install.cmake creates these files for an installed NTK
# these two would only differ in paths, so common variables are set here
#######################################################################

include(cmake/variables.cmake)

#######################################################################
# final config and export
#######################################################################

include(cmake/export.cmake)

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/n_config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/NTK/n_config.h
  @ONLY
)

#######################################################################
# options to build test/demo and example programs
#######################################################################

if(NTK_BUILD_TEST)
  add_subdirectory(demos)
endif(NTK_BUILD_TEST)

if(NTK_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif(NTK_BUILD_EXAMPLES)

# automated tests: ctest --preset default (see tests/CMakeLists.txt)

option(NTK_BUILD_UNIT_TESTS "build the automated tests" OFF)
if(NTK_BUILD_UNIT_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif(NTK_BUILD_UNIT_TESTS)

#######################################################################
# Create and install version config file 'NTKConfigVersion.cmake'
#######################################################################

include(CMakePackageConfigHelpers)

write_basic_package_version_file(NTKConfigVersion.cmake
  # [VERSION requiredVersion]       # defaults to project version
  COMPATIBILITY SameMinorVersion
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/NTKConfigVersion.cmake
  DESTINATION ${NTK_CONFIG_PATH}
)

#######################################################################
# installation
#######################################################################

include(cmake/install.cmake)

#######################################################################
# Generate Library Export Headers          *** EXPERIMENTAL *** WIP ***
#######################################################################

# Enable (1) or disable (0) generation of experimental headers (WIP)
set(GENERATE_EXPORT_HEADERS 0)

if(NTK_BUILD_SHARED_LIBS AND GENERATE_EXPORT_HEADERS)

  include(GenerateExportHeader)

  generate_export_header(ntk_SHARED
    BASE_NAME fl
    EXPORT_FILE_NAME NTK/ntk_export.h
    STATIC_DEFINE NTK_STATIC_LIB
  )

  if(NOT MSVC)

    # Visual Studio builds only one shared lib (DLL)

    generate_export_header(ntk_images_SHARED
      BASE_NAME n_images
      EXPORT_FILE_NAME NTK/ntk_images_export.h
      STATIC_DEFINE NTK_STATIC_LIB
    )

    generate_export_header(ntk_forms_SHARED
      BASE_NAME n_forms
      EXPORT_FILE_NAME NTK/ntk_forms_export.h
      STATIC_DEFINE NTK_STATIC_LIB
    )

    generate_export_header(ntk_gl_SHARED
      BASE_NAME n_gl
      EXPORT_FILE_NAME NTK/ntk_gl_export.h
      STATIC_DEFINE NTK_STATIC_LIB
    )

  endif(NOT MSVC)

endif(NTK_BUILD_SHARED_LIBS AND GENERATE_EXPORT_HEADERS)

#######################################################################
# Output Build Configuration Summary
#######################################################################

include(FeatureSummary)         # CMake Feature Summary
include(cmake/n_summary.cmake) # special NTK summary macros

# CMake Feature Summary

message("")
set(_descr "${PROJECT_NAME} ${NTK_VERSION} generated by CMake ${CMAKE_VERSION}")
feature_summary(WHAT ALL DESCRIPTION "Configuration Summary for ${_descr} --\n")

# NTK specific build configuration and options (see macros in n_summary.cmake)

#                "title"               dir  build (bool)             option to set
n_summary_build("Static libraries"    lib  TRUE                     "n/a")
n_summary_build("Shared libraries"    lib  NTK_BUILD_SHARED_LIBS   NTK_BUILD_SHARED_LIBS)
n_summary_build("The forms library"   lib  NTK_BUILD_FORMS         NTK_BUILD_FORMS)
n_summary_build("The OpenGL library"  lib  NTK_USE_GL              NTK_BUILD_GL)
n_summary_build("nuid"               bin  NTK_BUILD_NUID         NTK_BUILD_NUID)
n_summary_build("ntk-options"        bin  NTK_BUILD_NTK_OPTIONS  NTK_BUILD_NTK_OPTIONS)

n_summary_build("Demo programs"     bin/demos     NTK_BUILD_TEST      NTK_BUILD_TEST)
n_summary_build("Example programs"  bin/examples  NTK_BUILD_EXAMPLES  NTK_BUILD_EXAMPLES)

message(STATUS "")

if(CMAKE_BUILD_TYPE STREQUAL "")
  n_summary("Build configuration" "<unspecified>")
else()
  n_summary("Build configuration" "${CMAKE_BUILD_TYPE}")
endif()

n_summary("Installation prefix" "${CMAKE_INSTALL_PREFIX}")

message("")
#                "title"           name  system library if used
n_summary_image("Bundled Libraries" JPEG  LIB_jpeg)
n_summary_image(""                  PNG   LIB_png)
n_summary_image(""                  ZLIB  LIB_zlib)

if(NTK_BACKEND_WAYLAND)
  if(USE_SYSTEM_LIBDECOR)
    n_summary("" "Libdecor = System: ${SYSTEM_LIBDECOR_LINK_LIBRARIES}")
  else()
    n_summary("" "Libdecor = Bundled")
  endif()
  n_summary_yn("Use DBUS" DBUS_FOUND)
endif(NTK_BACKEND_WAYLAND)

message("")

if(UNIX AND NOT (APPLE AND NOT NTK_BACKEND_X11))

  if(NTK_BACKEND_WAYLAND)
    if(NTK_BACKEND_X11)
      n_summary("Use Wayland" "Yes (can also run as X11 client)")
    else()
      n_summary("Use Wayland" "Yes (cannot run as X11 client)")
    endif(NTK_BACKEND_X11)
  else()
    n_summary("Use Wayland" "No (X11 is used)")
  endif(NTK_BACKEND_WAYLAND)

  n_summary_yn("All drawing uses Cairo" NTK_USE_CAIRO)

  n_summary_yn("Use Pango" USE_PANGO)
  if(NOT USE_PANGO)
    n_summary_yn("Use Xft" USE_XFT)
  endif()

endif()

set(title "N_Cairo_Window support")
if(NTK_HAVE_CAIROEXT)
  n_summary("${title}" "Yes (extended)")
elseif(NTK_HAVE_CAIRO)
  n_summary("${title}" "Yes (standard)")
else()
  n_summary("${title}" "No")
endif()

n_summary_yn("Use std::" NTK_USE_STD)

message("")
message(STATUS "End of Configuration Summary --\n")

# optional info for "modern CMake"

if(0) # debug built library and nuid targets
  message(STATUS "------------------------ TARGETS ------------------------")
  foreach(tgt ntk nuid nuid-cmd options options-cmd images gl vulkan metal forms cairo jpeg png z)
    if(TARGET ntk::${tgt})
      message("Target: ntk::${tgt}")
      # n_debug_target(ntk::${tgt})
    endif()
    if(TARGET ntk::${tgt}-shared)
      message("Target: ntk::${tgt}-shared")
      # n_debug_target(ntk::${tgt}-shared)
    endif()
  endforeach()
  message(STATUS "---------------------------------------------------------")
endif()
