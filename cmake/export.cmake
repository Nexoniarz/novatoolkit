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

# Set the fluid executable path used to create .cxx/.h from .fl files

if(NTK_BUILD_FLUID AND NOT CMAKE_CROSSCOMPILING)
  # Use the fluid executable we build using its namespaced target name
  if(WIN32)
    set(NTK_FLUID_EXECUTABLE ntk::fluid-cmd)
    set(FLUID_EXPORT fluid fluid-cmd)      # export fluid and fluid-cmd
  else()
    set(NTK_FLUID_EXECUTABLE ntk::fluid)
    set(FLUID_EXPORT fluid)                # export fluid
  endif()
else()
  # We don't build fluid /or/ we are cross-compiling (or both):
  # we need to find a fluid executable on the build host.
  # The search is restricted to the user's PATH (environment).
  find_program(NTK_FLUID_HOST
    NAMES fluid fluid.exe
    PATHS ENV PATH
    NO_DEFAULT_PATH
    NO_CMAKE_FIND_ROOT_PATH
  )
  if(NOT NTK_FLUID_HOST)
    message(STATUS "Warning: fluid not found on the build system!")
  endif()
  # Note: this *may* assign "NTK_FLUID_HOST-NOTFOUND"
  set(NTK_FLUID_EXECUTABLE "${NTK_FLUID_HOST}")
  set(FLUID_EXPORT "")                     # don't export fluid
endif(NTK_BUILD_FLUID AND NOT CMAKE_CROSSCOMPILING)

if(0) # Debug
  message(STATUS "##############################################################")
  message(STATUS "[export.cmake] INFO: Did we find fluid?")
  n_debug_var(NTK_FLUID_HOST)
  n_debug_var(NTK_FLUID_EXECUTABLE)
  n_debug_var(NTK_BUILD_FLUID)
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
    ${FLUID_EXPORT}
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
if(IOS)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-ios.cmake ${CMAKE_CURRENT_BINARY_DIR}/ntk-ios.cmake COPYONLY)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-ios-Info.plist.in ${CMAKE_CURRENT_BINARY_DIR}/ntk-ios-Info.plist.in COPYONLY)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/ibm-plex-sans/IBMPlexSans.ttf ${CMAKE_CURRENT_BINARY_DIR}/fonts/IBMPlexSans.ttf COPYONLY)
endif()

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
