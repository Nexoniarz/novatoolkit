#
# Export CMake file to build the NTK project using CMake (www.cmake.org)
#
# Originally written by Michael Surette
#
# Copyright 1998-2024 by Bill Spitzak and others.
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
# final config and export
#######################################################################

# Set the nuid executable path used to create .cxx/.h from .fl files

if(NTK_BUILD_NUID AND NOT CMAKE_CROSSCOMPILING)
  # Use the nuid executable we build using its namespaced target name
  if(WIN32)
    set(NTK_NUID_EXECUTABLE ntk::nuid-cmd)
    set(NUID_EXPORT nuid nuid-cmd)      # export nuid and nuid-cmd
  else()
    set(NTK_NUID_EXECUTABLE ntk::nuid)
    set(NUID_EXPORT nuid)                # export nuid
  endif()
else()
  # We don't build nuid /or/ we are cross-compiling (or both):
  # we need to find a nuid executable on the build host.
  # The search is restricted to the user's PATH (environment).
  find_program(NTK_NUID_HOST
    NAMES nuid nuid.exe
    PATHS "${PROJECT_SOURCE_DIR}/build/bin" ENV PATH          # the preset "default" puts it there
    NO_DEFAULT_PATH
    NO_CMAKE_FIND_ROOT_PATH
  )
  if(NTK_NUID_HOST AND NOT EXISTS "${NTK_NUID_HOST}")
    message(FATAL_ERROR "NUID writes code during the build and has to run on this computer, but there is no\n"
      "${NTK_NUID_HOST}\nBuild NTK for this computer first: cmake --preset default && cmake --build --preset default")
  endif()
  if(NOT NTK_NUID_HOST)
    message(STATUS "Warning: nuid not found on the build system!")
  endif()
  # Note: this *may* assign "NTK_NUID_HOST-NOTFOUND"
  set(NTK_NUID_EXECUTABLE "${NTK_NUID_HOST}")
  set(NUID_EXPORT "")                     # don't export nuid
endif(NTK_BUILD_NUID AND NOT CMAKE_CROSSCOMPILING)

if(0) # Debug
  message(STATUS "##############################################################")
  message(STATUS "[export.cmake] INFO: Did we find nuid?")
  n_debug_var(NTK_NUID_HOST)
  n_debug_var(NTK_NUID_EXECUTABLE)
  n_debug_var(NTK_BUILD_NUID)
  n_debug_var(CMAKE_CROSSCOMPILING)
  message(STATUS "##############################################################")
endif()

# set ntk-options export names (built or not, Windows)
if(NTK_BUILD_NTK_OPTIONS)
  set(NTK_OPTIONS_EXPORT ntk-options)
  if(WIN32)
    list(APPEND NTK_OPTIONS_EXPORT ntk-options-cmd)
  endif()
else()
  set(NTK_OPTIONS_EXPORT)
endif()

# generate NTK-Targets.cmake for build directory use
set(export_targets
    ${NTK_LIBRARIES}
    ${NTK_LIBRARIES_SHARED}
    ${NUID_EXPORT}
    ${NTK_OPTIONS_EXPORT}
)
export(TARGETS
          ${export_targets}
       FILE
          ${CMAKE_CURRENT_BINARY_DIR}/NTK-Targets.cmake
       NAMESPACE
          ntk::)

# generate NTK-Functions.cmake for build directory use
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/NTK-Functions.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/NTK-Functions.cmake
  COPYONLY
)
set(NTK_APPS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/cmake)           # ntk-ios.cmake, ntk-android.cmake

# generate NTKConfig.cmake for build directory use
set(INCLUDE_DIRS "${NTK_INCLUDE_DIRS}")
if(NTK_HAVE_CAIRO OR NTK_USE_CAIRO)
  list(APPEND INCLUDE_DIRS ${PKG_CAIRO_INCLUDE_DIRS})
endif()
list(REMOVE_DUPLICATES INCLUDE_DIRS)
set(CONFIG_PATH ${CMAKE_CURRENT_BINARY_DIR})

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/NTKConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/NTKConfig.cmake
  @ONLY
)

# generate ntk-config for build directory use
set(prefix ${CMAKE_CURRENT_BINARY_DIR})
set(exec_prefix "\${prefix}")
set(includedir "${CMAKE_CURRENT_SOURCE_DIR}")
set(BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}")
set(libdir "\${exec_prefix}/lib")
set(srcdir ".")

set(LIBNAME "${libdir}/libntk.a")

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-config.in"
  "${CMAKE_CURRENT_BINARY_DIR}/ntk-config"
  @ONLY
)

# Set execute permissions on ntk-config in the build directory.
# Note: file(CHMOD) is available since CMake 3.19,
# use fallback before CMake 3.19

if(CMAKE_VERSION VERSION_LESS 3.19)
  if(UNIX OR MSYS OR MINGW)
    execute_process(COMMAND chmod 755 ntk-config
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
  endif()
else(CMAKE_VERSION VERSION_LESS 3.19)
  file(CHMOD "${CMAKE_CURRENT_BINARY_DIR}/ntk-config"
        PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                    GROUP_READ GROUP_EXECUTE
                    WORLD_READ WORLD_EXECUTE)
endif(CMAKE_VERSION VERSION_LESS 3.19)

# prepare some variables for config.h

if(IS_ABSOLUTE "${NTK_DATADIR}")
  set(PREFIX_DATA "${NTK_DATADIR}/ntk")
else(IS_ABSOLUTE "${NTK_DATADIR}")
  set(PREFIX_DATA "${CMAKE_INSTALL_PREFIX}/${NTK_DATADIR}/ntk")
endif(IS_ABSOLUTE "${NTK_DATADIR}")

if(IS_ABSOLUTE "${NTK_DOCDIR}")
  set(PREFIX_DOC "${NTK_DOCDIR}/ntk")
else(IS_ABSOLUTE "${NTK_DOCDIR}")
  set(PREFIX_DOC "${CMAKE_INSTALL_PREFIX}/${NTK_DOCDIR}/ntk")
endif(IS_ABSOLUTE "${NTK_DOCDIR}")

set(CONFIG_H_IN cmake/configh.cmake.in)
set(CONFIG_H config.h)

# generate config.h

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_H_IN}"
  "${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_H}"
  @ONLY
)

if(NTK_INSTALL_LINKS)
  # Set PREFIX_INCLUDE to the proper value.
  if(IS_ABSOLUTE ${NTK_INCLUDEDIR})
    set(PREFIX_INCLUDE ${NTK_INCLUDEDIR})
  else()
    set(PREFIX_INCLUDE "${CMAKE_INSTALL_PREFIX}/${NTK_INCLUDEDIR}")
  endif(IS_ABSOLUTE ${NTK_INCLUDEDIR})
  configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/install-symlinks.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/install-symlinks.cmake"
    @ONLY)
endif(NTK_INSTALL_LINKS)
