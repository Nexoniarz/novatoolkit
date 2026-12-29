#
# Installation support for building the NTK project using CMake (www.cmake.org)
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
# installation
#######################################################################

# generate uninstall target
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cmake_uninstall.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
  @ONLY
)
add_custom_target(uninstall
  "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_BINARY_DIR}/cmake_uninstall.cmake"
)

install(DIRECTORY
  ${CMAKE_CURRENT_SOURCE_DIR}/include/NTK
  DESTINATION ${NTK_INCLUDEDIR} USE_SOURCE_PERMISSIONS
  FILES_MATCHING
    PATTERN "*.[hH]"
    PATTERN "n_config.h" EXCLUDE
)

install(DIRECTORY
  ${CMAKE_CURRENT_BINARY_DIR}/NTK
  DESTINATION ${NTK_INCLUDEDIR} USE_SOURCE_PERMISSIONS
  FILES_MATCHING
    PATTERN "*.[hH]"
)

if(NTK_INSTALL_LINKS)
  install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/install-symlinks.cmake)
endif(NTK_INSTALL_LINKS)

# generate NTKConfig.cmake for installed directory use
set(INCLUDE_DIRS ${CMAKE_INSTALL_PREFIX}/include)
if(NTK_HAVE_CAIRO)
  list(APPEND INCLUDE_DIRS ${PKG_CAIRO_INCLUDE_DIRS})
endif()

set(CONFIG_PATH ${CMAKE_INSTALL_PREFIX}/${NTK_CONFIG_PATH})

install(EXPORT NTK-Targets
  DESTINATION ${NTK_CONFIG_PATH}
  FILE NTK-Targets.cmake
  NAMESPACE ntk::
)

set(NTK_APPS_DIR "\${CMAKE_CURRENT_LIST_DIR}")
configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/NTKConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/etc/NTKConfig.cmake
  @ONLY
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/etc/NTKConfig.cmake
  DESTINATION ${NTK_CONFIG_PATH}
)

install(FILES
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/NTK-Functions.cmake
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-android.cmake
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-android-toolchain.cmake
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-ios.cmake
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-ios-Info.plist.in
  DESTINATION ${NTK_CONFIG_PATH}
)

# The ReliefUI scheme's fonts (IBM Plex, SIL OFL) and their license
file(GLOB PLEX_FONTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/ibm-plex/*.ttf)
install(FILES ${PLEX_FONTS} ${CMAKE_CURRENT_SOURCE_DIR}/third_party/fonts/ibm-plex/OFL-IBMPlex.txt
  DESTINATION ${CMAKE_INSTALL_DATADIR}/ntk/fonts)
# The themes that are also inside the library: to look at, and to start one's own from
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/themes/ DESTINATION ${CMAKE_INSTALL_DATADIR}/ntk/themes
  FILES_MATCHING PATTERN "*.theme.json")
if(ANDROID)
  install(DIRECTORY src/drivers/Android/java DESTINATION ${NTK_CONFIG_PATH})
endif()
if(IOS OR ANDROID)                               # next to the files that put them into apps
  install(FILES ${PLEX_FONTS} DESTINATION ${NTK_CONFIG_PATH}/fonts)
endif()

# Generate ntk-config

set(prefix ${CMAKE_INSTALL_PREFIX})
set(exec_prefix "\${prefix}")
set(includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
set(BINARY_DIR)
set(libdir "\${exec_prefix}/${CMAKE_INSTALL_LIBDIR}")
set(srcdir ".")

set(LIBNAME "${libdir}/libntk.a")

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ntk-config.in"
  "${CMAKE_CURRENT_BINARY_DIR}/bin/ntk-config"
  @ONLY
)

# Install ntk-config
# Note: no need to set execute perms, install(PROGRAMS) does this

install(PROGRAMS
  ${CMAKE_CURRENT_BINARY_DIR}/bin/ntk-config
  DESTINATION ${NTK_BINDIR}
)

# Install man pages of nuid and ntk-options

macro(INSTALL_MAN FILE LEVEL)
  install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/docs/manual/src/${FILE}.man
    DESTINATION ${NTK_MANDIR}/man${LEVEL}
    RENAME ${FILE}.${LEVEL}
  )
endmacro(INSTALL_MAN FILE LEVEL)

if(NTK_BUILD_NUID)
  INSTALL_MAN (nuid 1)
endif(NTK_BUILD_NUID)
if(NTK_BUILD_NTK_OPTIONS)
  INSTALL_MAN (ntk-options 1)
endif(NTK_BUILD_NTK_OPTIONS)
INSTALL_MAN (ntk-config 1)
INSTALL_MAN (ntk 3)

# Install the games

if(NTK_BUILD_TEST) # "OR NTK_BUILD_GAMES" (not yet implemented)

  set(games_ blocks sudoku)
  if(NTK_BUILD_NUID)
    list(APPEND games_ checkers)
  endif(NTK_BUILD_NUID)

  foreach(game_ ${games_})
    if(NTK_BUILD_SHARED_LIBS)
      set(tgt_ "${game_}-shared")
      if(TARGET ${tgt_})
        set_target_properties(${tgt_} PROPERTIES RUNTIME_OUTPUT_NAME ${game_})
      endif()
    else()
      set(tgt_ ${game_})
    endif()
    if(NOT TARGET ${tgt_})                       # it needs NUID, which wasn't found
      continue()
    endif()
    # note: do NOT "export" games - this could break CMake config files
    install(TARGETS ${tgt_}
            RUNTIME DESTINATION ${NTK_BINDIR}
            LIBRARY DESTINATION ${NTK_LIBDIR}
            ARCHIVE DESTINATION ${NTK_LIBDIR}
            BUNDLE  DESTINATION ${NTK_BINDIR} # macOS: bundles
    )
    # install man page
    INSTALL_MAN (${game_} 6)
  endforeach()
  unset(game_)
  unset(games_)
endif()
