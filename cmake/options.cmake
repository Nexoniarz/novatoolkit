#
# Main CMakeLists.txt to build the NTK project using CMake (www.cmake.org)
# Originally written by Michael Surette
#
# Copyright 1998-2025 by Bill Spitzak and others.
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
# Important implementation note for NTK developers
#######################################################################
#
# *FIXME* In the current version of NTK's CMake build files we're
# using 'include_directories()' to define directories that must be
# used in compile commands (typically "-Idirectories").
#
# include_directories() is a global command that affects *all* source
# files in the current directory and all subdirectories. This can lead
# to conflicts and should be replaced with target_include_directories()
# which can be applied to particular targets and source files only.
#
# This could remove some of these potential build conflicts, for
# instance # if the bundled image libs and Cairo or Pango are used
# together (Pango depends on Cairo and Cairo depends on libpng).
# However, this is not a proper solution!
#
# That said, order of "-I..." switches matters, and therefore the
# bundled libraries (png, jpeg, zlib) *must* appear before any other
# include_directories() statements that might introduce conflicts.
# Currently 'resources.cmake' is included before this file and thus
# 'include_directories(${FREETYPE_PATH})' is executed before this
# file but this doesn't matter.
#
# This *MUST* be fixed using target_include_directories() as
# appropriate but this would need a major rework.
#
# Albrecht-S April 6, 2022
#
#######################################################################

set(DEBUG_OPTIONS_CMAKE 0)
if(DEBUG_OPTIONS_CMAKE)
  message(STATUS "[** options.cmake **]")
  n_debug_var(WIN32)
  n_debug_var(NTK_LDLIBS)
endif(DEBUG_OPTIONS_CMAKE)

#######################################################################
# options
#######################################################################
set(NTK_OPTION_OPTIM ""
  CACHE STRING
  "custom optimization flags"
)
# *FIXME* add_definitions()
add_definitions(${NTK_OPTION_OPTIM})

#######################################################################
set(NTK_ARCHFLAGS ""
  CACHE STRING
  "custom architecture flags"
)
# *FIXME* add_definitions()
add_definitions(${NTK_ARCHFLAGS})

#######################################################################
#  Select MSVC (Visual Studio) Runtime: DLL (/MDx) or static (/MTx)
#  where x = 'd' for Debug builds, empty ('') for non-Debug builds.
#  Note: this might be handled better by the 'MSVC_RUNTIME_LIBRARY'
#  target property for each target rather than setting a global
#  CMake variable - but this version does the latter.
#  This also applies when using LLVM/clang on Windows (#1058).
#######################################################################

if(WIN32 AND NOT MINGW AND NOT MSYS)
  option(NTK_MSVC_RUNTIME_DLL "use MSVC Runtime-DLL (/MDx)" ON)
  if(NTK_MSVC_RUNTIME_DLL)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
  else()
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  endif()
else(WIN32 AND NOT MINGW AND NOT MSYS)
  # suppress CMake warning if the user sets NTK_MSVC_RUNTIME_DLL on other platforms
  if(DEFINED NTK_MSVC_RUNTIME_DLL)
    unset(NTK_MSVC_RUNTIME_DLL)
    unset(NTK_MSVC_RUNTIME_DLL CACHE)
  endif()
endif(WIN32 AND NOT MINGW AND NOT MSYS)

#######################################################################

if(IOS)
  set(NTK_BACKEND_X11 OFF CACHE BOOL "" FORCE)
elseif(APPLE)
  option(NTK_BACKEND_X11 "use X11" OFF)
  if(CMAKE_OSX_SYSROOT)
    list(APPEND NTK_CFLAGS "-isysroot ${CMAKE_OSX_SYSROOT}")
  endif(CMAKE_OSX_SYSROOT)
elseif(UNIX AND NOT ANDROID)
  option(NTK_BACKEND_X11 "use X11" ON)
endif()

#######################################################################
#  Bundled Library Options
#######################################################################

if(WIN32 OR ANDROID OR (APPLE AND NOT NTK_BACKEND_X11))
  option(NTK_USE_SYSTEM_LIBJPEG "use system libjpeg" OFF)
  option(NTK_USE_SYSTEM_LIBPNG  "use system libpng"  OFF)
  option(NTK_USE_SYSTEM_ZLIB    "use system zlib"    OFF)
else()
  option(NTK_USE_SYSTEM_LIBJPEG "use system libjpeg" ON)
  option(NTK_USE_SYSTEM_LIBPNG  "use system libpng"  ON)
  option(NTK_USE_SYSTEM_ZLIB    "use system zlib"    ON)
endif()

# Set default values of internal build options

set(NTK_USE_BUNDLED_JPEG FALSE)
set(NTK_USE_BUNDLED_PNG  FALSE)
set(NTK_USE_BUNDLED_ZLIB FALSE)

# Collect libraries to build ntk_images (starting empty)

set(NTK_IMAGE_LIBRARIES "")

#######################################################################
#  Ensure that png and zlib are both system or both local for compatibility
#######################################################################

if(NTK_USE_SYSTEM_ZLIB)
  find_package(ZLIB)
  if(NOT ZLIB_FOUND)
    set(NTK_USE_BUNDLED_ZLIB TRUE)
  endif()
else()
  set(NTK_USE_BUNDLED_ZLIB TRUE)
endif()

if(NTK_USE_SYSTEM_LIBPNG AND NOT NTK_USE_BUNDLED_ZLIB)
  find_package(PNG)
  if(NOT PNG_FOUND)
    set(NTK_USE_BUNDLED_PNG  TRUE)
    set(NTK_USE_BUNDLED_ZLIB TRUE)
  endif()
else()
  set(NTK_USE_BUNDLED_PNG  TRUE)
  set(NTK_USE_BUNDLED_ZLIB TRUE)
endif()

# Issue warnings if we deviate from the user's choice

if(NTK_USE_SYSTEM_LIBPNG AND NTK_USE_BUNDLED_PNG)
  message(STATUS "System PNG or ZLIB not usable, falling back to local PNG for compatibility.")
endif()

if(NTK_USE_SYSTEM_ZLIB AND NTK_USE_BUNDLED_ZLIB)
  message(STATUS "System PNG or ZLIB not usable, falling back to local ZLIB for compatibility.")
endif()

#######################################################################
#  Bundled Compression Library : zlib
#######################################################################

if(NTK_USE_BUNDLED_ZLIB)

  add_subdirectory(third_party/zlib)

  set(ZLIB_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/zlib)

  # FIXME - include_directories()
  include_directories(${ZLIB_INCLUDE_DIR})

endif()

set(HAVE_LIBZ 1)

#######################################################################
#  Bundled Image Library : libpng
#######################################################################

if(NTK_USE_BUNDLED_PNG)

  add_subdirectory(third_party/png)
  set(NTK_PNG_LIBRARIES ntk::png)
  list(APPEND NTK_IMAGE_LIBRARIES ntk::png)

  # Definitions for 'config.h' - do we still need this?
  # See also png/CMakeLists.txt (target_compile_definitions).
  # Note: config.h is generated by either configure or CMake,
  # hence we should support it in 1.4.x (may be changed in 1.5.0)

  set(HAVE_PNG_H 1)
  set(HAVE_PNG_GET_VALID 1)
  set(HAVE_PNG_SET_TRNS_TO_ALPHA 1)

  # *FIXME* include_directories()
  include_directories(${NTK_SOURCE_DIR}/third_party/png)

else() # use system libpng and zlib

  set(NTK_PNG_LIBRARIES ${PNG_LIBRARIES})
  list(APPEND NTK_IMAGE_LIBRARIES ${PNG_LIBRARIES})

  # *FIXME* include_directories()
  include_directories(${PNG_INCLUDE_DIRS})

  set(_INCLUDE_SAVED ${CMAKE_REQUIRED_INCLUDES})
  list(APPEND CMAKE_REQUIRED_INCLUDES ${PNG_INCLUDE_DIRS})

  # Note: we do not check for <libpng/png.h> explicitly.
  # This is assumed to exist if we have PNG_FOUND and don't find <png.h>

  # FIXME - Force search by unsetting the chache variable. Maybe use
  # FIXME - another cache variable to check for option changes?
  # unset(HAVE_PNG_H CACHE) # force search

  check_include_file(png.h HAVE_PNG_H)
  mark_as_advanced(HAVE_PNG_H)

  set(CMAKE_REQUIRED_INCLUDES ${_INCLUDE_SAVED})
  unset(_INCLUDE_SAVED)

endif()

set(HAVE_LIBPNG 1)

#######################################################################
#  Bundled Image Library : libjpeg
#######################################################################

if(NTK_USE_SYSTEM_LIBJPEG)
  find_package(JPEG)
  if(NOT JPEG_FOUND)
    set(NTK_USE_BUNDLED_JPEG TRUE)
    message(STATUS "cannot find system jpeg library - using built-in")
  endif()
else()
  set(NTK_USE_BUNDLED_JPEG TRUE)
endif()

if(NTK_USE_BUNDLED_JPEG)

  add_subdirectory(third_party/jpeg)
  set(NTK_JPEG_LIBRARIES ntk::jpeg)
  # list(APPEND NTK_IMAGE_LIBRARIES ntk::jpeg)

  # *FIXME* include_directories
  include_directories(${NTK_SOURCE_DIR}/third_party/jpeg)

else()

  set(NTK_JPEG_LIBRARIES ${JPEG_LIBRARIES})
  list(APPEND NTK_IMAGE_LIBRARIES ${JPEG_LIBRARIES})

endif()

set(HAVE_LIBJPEG 1)

#######################################################################

if(UNIX)
  option(NTK_INSTALL_LINKS "create backwards compatibility links" OFF)
  list(APPEND NTK_LDLIBS -lm)
  if(NOT APPLE AND NOT ANDROID)
    option(NTK_BACKEND_WAYLAND "support the Wayland backend" ON)
  endif()
  if(NTK_BACKEND_WAYLAND)
    pkg_check_modules(WLDCLIENT IMPORTED_TARGET wayland-client>=1.18)
    pkg_check_modules(WLDCURSOR IMPORTED_TARGET wayland-cursor)
    pkg_check_modules(WLDPROTO IMPORTED_TARGET wayland-protocols>=1.15)
    pkg_check_modules(XKBCOMMON IMPORTED_TARGET xkbcommon)
    if(NOT(WLDCLIENT_FOUND AND WLDCURSOR_FOUND AND WLDPROTO_FOUND AND XKBCOMMON_FOUND))
      message(STATUS "Not all software modules 'wayland-client>=1.18 wayland-cursor wayland-protocols>=1.15 xkbcommon' are present")
      message(STATUS "Consequently, NTK_BACKEND_WAYLAND is turned off.")
      unset(NTK_BACKEND_WAYLAND CACHE)
      set(NTK_BACKEND_WAYLAND 0)
    endif(NOT(WLDCLIENT_FOUND AND WLDCURSOR_FOUND AND WLDPROTO_FOUND AND XKBCOMMON_FOUND))
  endif(NTK_BACKEND_WAYLAND)

  if(NTK_BACKEND_WAYLAND)
    set(NTK_USE_WAYLAND 1)
    if(NTK_BACKEND_X11)
      include(FindX11)
    endif()
    if(NTK_BACKEND_X11 AND X11_FOUND)
      set(NTK_USE_X11 1) # build a hybrid Wayland/X11 library
    else()
      set(NTK_USE_X11 0) # build a Wayland-only library
    endif()
    unset(NTK_GRAPHICS_CAIRO CACHE)
    set(NTK_GRAPHICS_CAIRO TRUE CACHE BOOL "all drawing to X11 windows uses Cairo")
    option(NTK_USE_DBUS "use D-Bus - required to detect the cursor theme" ON)
    option(NTK_USE_SYSTEM_LIBDECOR "use libdecor from the system" ON)
    set(USE_SYSTEM_LIBDECOR 1)
    unset(NTK_USE_XRENDER CACHE)
    unset(NTK_USE_XINERAMA CACHE)
    unset(NTK_USE_XFT CACHE)
    unset(NTK_USE_XCURSOR CACHE)
    unset(NTK_USE_XFIXES CACHE)
    if(X11_FOUND)
      if(NOT X11_Xfixes_FOUND)
        message(WARNING "Install development headers for libXfixes (e.g., libxfixes-dev)")
      endif()
      set(HAVE_XFIXES 1)
      if(NOT X11_Xrender_FOUND)
        message(WARNING "Install development headers for libXrender (e.g., libxrender-dev)")
      endif()
      set(HAVE_XRENDER 1)
      if(NOT X11_Xft_FOUND)
        message(WARNING "Install development headers for libXft (e.g., libxft-dev)")
      endif()
      set(USE_XFT 1)
      if(NOT X11_Xcursor_FOUND)
        message(WARNING "Install development headers for libXcursor (e.g., libxcursor-dev)")
      endif()
      set(HAVE_XCURSOR 1)
      if(NOT X11_Xinerama_FOUND)
        message(WARNING "Install development headers for libXinerama (e.g., libxinerama-dev)")
      endif()
      set(HAVE_XINERAMA 1)
      if(NOT (X11_Xfixes_FOUND AND X11_Xrender_FOUND AND X11_Xft_FOUND AND X11_Xcursor_FOUND
          AND X11_Xinerama_FOUND))
        message(FATAL_ERROR "*** Terminating: one or more required software package(s) missing.")
      endif()
    endif(X11_FOUND)
    unset(NTK_USE_PANGO CACHE)
    set(NTK_USE_PANGO TRUE CACHE BOOL "use lib Pango")
    if(NTK_USE_SYSTEM_LIBDECOR)
      pkg_check_modules(SYSTEM_LIBDECOR IMPORTED_TARGET libdecor-0>=0.2.0 QUIET)
      if(NOT SYSTEM_LIBDECOR_FOUND)
        message(STATUS "Warning: system libdecor doesn't satisfy version ≥ 0.2.0,")
        message(STATUS "         using bundled libdecor library instead.")
        set(USE_SYSTEM_LIBDECOR 0)
      else()
        pkg_get_variable(LIBDECOR_LIBDIR libdecor-0 libdir)
        set(LIBDECOR_PLUGIN_DIR ${LIBDECOR_LIBDIR}/libdecor/plugins-1)
        if(EXISTS ${LIBDECOR_PLUGIN_DIR} AND IS_DIRECTORY ${LIBDECOR_PLUGIN_DIR})
          set(LIBDECOR_PLUGIN_DIR "\"${LIBDECOR_PLUGIN_DIR}\"" )
        else()
          set(USE_SYSTEM_LIBDECOR 0)
        endif()
      endif(NOT SYSTEM_LIBDECOR_FOUND)
    else()
      set(USE_SYSTEM_LIBDECOR 0)
    endif(NTK_USE_SYSTEM_LIBDECOR)

    if(USE_SYSTEM_LIBDECOR)
      set(NTK_USE_LIBDECOR_GTK ON)
    else()
      option(NTK_USE_LIBDECOR_GTK "Allow to use libdecor's GTK plugin" ON)
    endif(USE_SYSTEM_LIBDECOR)

    if(${CMAKE_HOST_SYSTEM_NAME} STREQUAL "FreeBSD")
      check_include_file(linux/input.h LINUX_INPUT_H)
      if(NOT LINUX_INPUT_H)
        message(FATAL_ERROR "Required include file 'linux/input.h' is missing. Please install package 'evdev-proto'")
      endif(NOT LINUX_INPUT_H)
    endif(${CMAKE_HOST_SYSTEM_NAME} STREQUAL "FreeBSD")

  endif(NTK_BACKEND_WAYLAND)
endif(UNIX)

if(WIN32 AND NOT MSVC)
  list(APPEND NTK_LDLIBS "-ld2d1 -ldwrite -ld3d11 -ldxguid -lmsimg32")   # for ntk-config
endif()

#######################################################################
option(NTK_OPTION_STD "allow NTK to use some std:: features" OFF)
if(NTK_OPTION_STD)
  set(NTK_USE_STD 1)
else()
  set(NTK_USE_STD 0)
endif()

#######################################################################

# find X11 libraries and headers
set(PATH_TO_XLIBS)
if((NOT APPLE OR NTK_BACKEND_X11) AND NOT WIN32 AND NOT ANDROID AND NOT NTK_BACKEND_WAYLAND)
  include(FindX11)
  if(X11_FOUND)
    set(NTK_USE_X11 1)
    list(APPEND NTK_LDLIBS -lX11)
    if(X11_Xext_FOUND)
      list(APPEND NTK_LDLIBS -lXext)
    endif(X11_Xext_FOUND)
    get_filename_component(PATH_TO_XLIBS ${X11_X11_LIB} PATH)
  endif(X11_FOUND)
endif()

if(APPLE AND NTK_BACKEND_X11)
  if(NOT(${CMAKE_SYSTEM_VERSION} VERSION_LESS 17.0.0)) # a.k.a. macOS version ≥ 10.13
    list(APPEND NTK_CFLAGS "-D_LIBCPP_HAS_THREAD_API_PTHREAD")
  endif(NOT(${CMAKE_SYSTEM_VERSION} VERSION_LESS 17.0.0))
  # FIXME: include_directories(!)
  # FIXME: how can we implement "AFTER SYSTEM" ?
  include_directories(AFTER SYSTEM /opt/X11/include/freetype2)
  include_directories(AFTER SYSTEM /opt/X11/include) # for Xft.h
  if(PATH_TO_XLIBS)
    set(LDFLAGS "-L${PATH_TO_XLIBS} ${LDFLAGS}")
  endif(PATH_TO_XLIBS)
  if(X11_INCLUDE_DIR)
    set(TEMP_INCLUDE_DIR ${X11_INCLUDE_DIR})
    list(TRANSFORM TEMP_INCLUDE_DIR PREPEND "-I")
    list(APPEND NTK_CFLAGS "${TEMP_INCLUDE_DIR}")
  endif(X11_INCLUDE_DIR)
endif(APPLE AND NTK_BACKEND_X11)

#######################################################################
option(NTK_USE_POLL "use poll if available" OFF)
mark_as_advanced(NTK_USE_POLL)

if(NTK_USE_POLL)
  check_symbol_exists(poll   "poll.h"   USE_POLL)
endif(NTK_USE_POLL)

#######################################################################
option(NTK_BUILD_SHARED_LIBS
  "Build shared libraries in addition to static libraries"
  OFF
)

#######################################################################

option(NTK_OPTION_PRINT_SUPPORT      "allow print support"        ON)
option(NTK_OPTION_FILESYSTEM_SUPPORT "allow file system support"  ON)

option(NTK_BUILD_FORMS        "Build forms compatibility library" ON)
if(ANDROID OR IOS)                # the tools are for the desktop
  set(NTK_BUILD_NUID OFF CACHE BOOL "" FORCE)
  set(NTK_BUILD_NTK_OPTIONS OFF CACHE BOOL "" FORCE)
endif()

option(NTK_BUILD_NUID        "Build NUID"                       ON)
option(NTK_BUILD_NTK_OPTIONS "Build ntk-options"                ON)
option(NTK_BUILD_EXAMPLES     "Build example programs"            OFF)

if(IOS)                                          # the demos are older programs for the desktop
  set(NTK_BUILD_TEST OFF CACHE BOOL "" FORCE)
endif()
if(NTK_IS_TOPLEVEL)
  option(NTK_BUILD_TEST       "Build test/demo programs"          ON)
else()
  option(NTK_BUILD_TEST       "Build test/demo programs"          OFF)
endif()

if(NTK_BUILD_FORMS)
  set(NTK_HAVE_FORMS 1)
else()
  set(NTK_HAVE_FORMS 0)
endif()

#######################################################################
if(DOXYGEN_FOUND)
  option(NTK_BUILD_HTML_DOCS "build html docs" ON)
  option(NTK_INSTALL_HTML_DOCS "install html docs" OFF)
  option(NTK_BUILD_NUID_DOCS "build NUID docs" OFF)
  option(NTK_INSTALL_NUID_DOCS "install NUID docs" OFF)

  option(NTK_INCLUDE_DRIVER_DOCS "include driver (developer) docs" OFF)
  mark_as_advanced(NTK_INCLUDE_DRIVER_DOCS)

  if(LATEX_FOUND)
    option(NTK_BUILD_PDF_DOCS "build pdf docs" ON)
    option(NTK_INSTALL_PDF_DOCS "install pdf docs" OFF)
  endif(LATEX_FOUND)
endif(DOXYGEN_FOUND)

if(NTK_BUILD_HTML_DOCS OR NTK_BUILD_PDF_DOCS)
  add_subdirectory(docs/manual)
endif(NTK_BUILD_HTML_DOCS OR NTK_BUILD_PDF_DOCS)

if(NTK_BUILD_NUID_DOCS)
  add_subdirectory(tools/nuid/documentation)
endif(NTK_BUILD_NUID_DOCS)

#######################################################################
# Include optional Cairo support
#######################################################################

option(NTK_OPTION_CAIRO_WINDOW "add support for N_Cairo_Window" OFF)
option(NTK_OPTION_CAIRO_EXT
  "use NTK code instrumentation for Cairo extended use" OFF
)

set(NTK_HAVE_CAIRO 0)
set(NTK_HAVE_CAIROEXT 0)

if(NTK_OPTION_CAIRO_WINDOW OR NTK_OPTION_CAIRO_EXT)

  # On Windows we don't use pkg-config *if* NTK_CAIRO_DIR is set
  # to prevent that CMake finds the system lib(s).

  if(WIN32 AND NTK_CAIRO_DIR)
    set(PKG_CAIRO_FOUND FALSE)
  else()
    pkg_search_module(PKG_CAIRO cairo)
  endif()

  if(PKG_CAIRO_FOUND)
    set(NTK_HAVE_CAIRO 1)
    if(NTK_OPTION_CAIRO_EXT)
      set(NTK_HAVE_CAIROEXT 1)
    endif(NTK_OPTION_CAIRO_EXT)

    list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${PKG_CAIRO_INCLUDE_DIRS})

    # Cairo libs and flags for ntk-config

    # Hint: use either PKG_CAIRO_* or PKG_CAIRO_STATIC_* variables to
    # create the list of libraries used to link programs with Cairo
    # by running ntk-config --use-cairo --compile ...
    # Currently we're using the non-STATIC variables to link Cairo shared.

    set(CAIROLIBS)
    foreach(lib ${PKG_CAIRO_LIBRARIES})
      list(APPEND CAIROLIBS "-l${lib}")
    endforeach()

    string(REPLACE ";" " " CAIROLIBS  "${CAIROLIBS}")
    string(REPLACE ";" " " CAIROFLAGS "${PKG_CAIRO_CFLAGS}")

  else(PKG_CAIRO_FOUND)

    if(NOT WIN32)
      message(STATUS "*** Cairo was requested but not found - please check your Cairo installation")
      message(STATUS "***   or disable options NTK_OPTION_CAIRO_WINDOW and NTK_OPTION_CAIRO_EXT.")
      message(FATAL_ERROR "*** Terminating: missing Cairo libs or headers.")
    endif()

    # Tweak Cairo includes / libs / paths for Windows (TEMPORARY solution).
    # Todo: find a better way to set the required variables and flags!
    # The current version was tested with 32-bit (MinGW) and 64-bit (Visual
    # Studio and MSYS2). The latter can also be used with the Cairo library
    # provided by MSYS2, but then the build depends on the MSYS2 installation.
    # AlbrechtS (05/2024)

    message(STATUS "--- Cairo not found: trying to find Cairo for Windows ...")

    if(CMAKE_SIZEOF_VOID_P STREQUAL "8")
      set(_cairo_suffix x64)
    else()
      set(_cairo_suffix x86)
    endif()

    find_library(NTK_CAIRO_LIB cairo
                  PATHS ${NTK_CAIRO_DIR}
                  PATH_SUFFIXES lib lib/${_cairo_suffix}
                  NO_DEFAULT_PATH
                )

    if(NOT NTK_CAIRO_DIR AND NOT NTK_CAIRO_LIB)
      message(STATUS "--- Please set NTK_CAIRO_DIR to point to the Cairo installation folder ...")
      message(STATUS "    ... with files 'include/cairo.h' and 'lib/${_cairo_suffix}/cairo.lib'")
      message(STATUS "--- Example: cmake -DNTK_CAIRO_DIR=\"C:/cairo-windows\" ...")
      message(STATUS "--- Note: this may be changed in the future.")
      message(FATAL_ERROR "*** Terminating: missing Cairo libs or headers.")
    endif()

    set(CAIROLIBS "-lcairo")                             # should be correct: needs cairo.lib

    # Simulate results of 'pkg_search_module (PKG_CAIRO cairo)' and more (above).
    # These variables will be used later

    set(PKG_CAIRO_LIBRARIES "cairo")
    set(PKG_CAIRO_INCLUDE_DIRS "${NTK_CAIRO_DIR}/include")
    set(PKG_CAIRO_LIBRARY_DIRS "${NTK_CAIRO_DIR}/lib/${_cairo_suffix}/")

    # FIXME - include_directories()
    include_directories(${PKG_CAIRO_INCLUDE_DIRS})

    set(NTK_HAVE_CAIRO 1)
    if(NTK_OPTION_CAIRO_EXT)
      set(NTK_HAVE_CAIROEXT 1)
    endif(NTK_OPTION_CAIRO_EXT)

  endif(PKG_CAIRO_FOUND)

  if(0) # 1 = DEBUG, 0 = no output
    message(STATUS "--- options.cmake: Cairo related variables ---")
    if(WIN32)
      n_debug_var(NTK_CAIRO_DIR)
      n_debug_var(_cairo_suffix)
    endif()
    n_debug_pkg(PKG_CAIRO cairo)
    message(STATUS "--- ntk-config/Cairo variables ---")
    n_debug_var(NTK_LDLIBS)
    n_debug_var(CAIROFLAGS)
    n_debug_var(CAIROLIBS)
    message(STATUS "--- End of Cairo related variables ---")
  endif() # 1 = DEBUG, ...

  unset(_cairo_suffix)

endif(NTK_OPTION_CAIRO_WINDOW OR NTK_OPTION_CAIRO_EXT)

#######################################################################

option(NTK_OPTION_SVG "read/write SVG image files" ON)

if(NTK_OPTION_SVG)
  set(NTK_USE_SVG 1)
else()
  set(NTK_USE_SVG 0)
endif(NTK_OPTION_SVG)

#######################################################################

# FIXME: GLU libs have already been searched in resources.cmake

set(HAVE_GL LIB_GL OR LIB_MesaGL)
set(NTK_USE_GL FALSE)
if(IOS)                                          # its OpenGL ES is on its way out
  set(NTK_BUILD_GL OFF CACHE BOOL "" FORCE)
  set(HAVE_GL FALSE)
endif()

if(HAVE_GL)
  option(NTK_BUILD_GL "use OpenGL and build ntk_gl library" ON)
  if(NTK_BUILD_GL)
    set(NTK_USE_GL TRUE)
  endif()
endif()

if(NTK_BUILD_GL AND ANDROID)                     # OpenGL ES, part of the system
  set(OPENGL_FOUND FALSE)                        # (the desktop's OpenGL)
  set(HAVE_GL FALSE)
  set(OPENGL_LIBRARIES EGL GLESv3)
  set(HAVE_GL_GLU_H FALSE)
elseif(NTK_BUILD_GL)
  if(NTK_BACKEND_WAYLAND)
    pkg_check_modules(WLD_EGL IMPORTED_TARGET wayland-egl)
    pkg_check_modules(PKG_EGL IMPORTED_TARGET egl)
    pkg_check_modules(PKG_GL  IMPORTED_TARGET gl)
    pkg_check_modules(PKG_GLU IMPORTED_TARGET glu)

    if(NOT (WLD_EGL_FOUND AND PKG_EGL_FOUND AND PKG_GL_FOUND AND PKG_GLU_FOUND))
      message(STATUS "Modules 'wayland-egl, egl, gl, and glu' are required to build for the Wayland backend.")
      message(FATAL_ERROR "*** Aborting ***")
    endif()

  endif(NTK_BACKEND_WAYLAND)

  if(NTK_BACKEND_X11)
    set(OPENGL_FOUND TRUE)
    find_library(OPENGL_LIB GL)
    get_filename_component(PATH_TO_GLLIB ${OPENGL_LIB} DIRECTORY)
    find_library(GLU_LIB GLU)
    get_filename_component(PATH_TO_GLULIB ${GLU_LIB} DIRECTORY)
    # FIXME: we should find a better way to resolve this issue:
    # with GL, must use XQuartz libX11 else "Insufficient GL support"
    set(OPENGL_LIBRARIES -L${PATH_TO_GLULIB} -L${PATH_TO_GLLIB} -lX11 -lGLU -lGL)
    find_path(OPENGL_INCLUDE_DIR NAMES GL/gl.h OpenGL/gl.h HINTS ${X11_INCLUDE_DIR})
    unset(HAVE_GL_GLU_H CACHE)
    find_file(HAVE_GL_GLU_H GL/glu.h PATHS ${X11_INCLUDE_DIR})
  else()
    find_package(OpenGL)
    if(APPLE)
      set(HAVE_GL_GLU_H ${HAVE_OPENGL_GLU_H})
    endif(APPLE)
  endif(NTK_BACKEND_X11)
else()
  set(OPENGL_FOUND FALSE)
  set(HAVE_GL FALSE)
  set(HAVE_GL_GLU_H FALSE)
  set(HAVE_GLXGETPROCADDRESSARB FALSE)
endif()

mark_as_advanced(OPENGL_LIB) # internal cache variable, not relevant for users

# FIXME: the following is necessary because this variable may have been removed
# from the cache above. It has been marked "advanced" before in resources.cmake.
mark_as_advanced(HAVE_GL_GLU_H)

# Note: GLLIBS is a CMake 'list' and is used exclusively to generate ntk-config !

# FIXME, this should be improved!
# We should probably deduct this from OPENGL_LIBRARIES but it turned
# out to be difficult since FindOpenGL seems to return different
# syntax depending on the platform (and maybe also CMake version).
# Hence we use the following code...

set(GLLIBS)
set(NTK_GL_FOUND FALSE)

if(OPENGL_FOUND)
  set(NTK_GL_FOUND TRUE)
  find_path(NTK_OPENGL_GLU_INCLUDE_DIR NAMES GL/glu.h OpenGL/glu.h HINTS ${OPENGL_INCLUDE_DIR} ${X11_INCLUDE_DIR})
  set(CMAKE_REQUIRED_INCLUDES ${OPENGL_INCLUDE_DIR}/GL ${NTK_OPENGL_GLU_INCLUDE_DIR})

  if(WIN32)
    list(APPEND GLLIBS -lglu32 -lopengl32)
  elseif(APPLE AND NOT NTK_BACKEND_X11)
    list(APPEND GLLIBS "-framework OpenGL")
  elseif(NTK_BACKEND_WAYLAND)
    foreach(_lib WLD_EGL PKG_EGL PKG_GLU PKG_GL)
      list(APPEND GLLIBS ${${_lib}_LDFLAGS})
    endforeach(_lib )
  else()
    list(APPEND GLLIBS -lGLU -lGL)
  endif(WIN32)

  # check if function glXGetProcAddressARB exists
  set(TEMP_REQUIRED_LIBRARIES ${CMAKE_REQUIRED_LIBRARIES})
  set(CMAKE_REQUIRED_LIBRARIES ${OPENGL_LIBRARIES})
  check_symbol_exists(glXGetProcAddressARB  "glx.h"   HAVE_GLXGETPROCADDRESSARB)
  set(CMAKE_REQUIRED_LIBRARIES ${TEMP_REQUIRED_LIBRARIES})
  unset(TEMP_REQUIRED_LIBRARIES)
endif(OPENGL_FOUND)

#######################################################################
# Vulkan: its headers are needed to build N_Vulkan_Window, nothing to run it.
# Apple's systems have Metal.

set(NTK_USE_VULKAN FALSE)
if(NOT APPLE)
  find_path(NTK_VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS ENV VULKAN_SDK PATH_SUFFIXES include Include)
  mark_as_advanced(NTK_VULKAN_INCLUDE_DIR)
  if(NTK_VULKAN_INCLUDE_DIR)
    option(NTK_BUILD_VULKAN "build N_Vulkan_Window (ntk::vulkan)" ON)
    if(NTK_BUILD_VULKAN)
      set(NTK_USE_VULKAN TRUE)
    endif()
  endif()
endif()

# Metal, on macOS and iOS

set(NTK_USE_METAL FALSE)
if(APPLE AND NOT NTK_BACKEND_X11)
  option(NTK_BUILD_METAL "build N_Metal_Window (ntk::metal)" ON)
  if(NTK_BUILD_METAL)
    set(NTK_USE_METAL TRUE)
  endif()
endif()

#######################################################################
option(NTK_OPTION_LARGE_FILE "enable large file support" ON)

if(NTK_OPTION_LARGE_FILE)
  if(NOT MSVC)
    add_definitions(-D_LARGEFILE_SOURCE -D_LARGEFILE64_SOURCE -D_FILE_OFFSET_BITS=64)
    list(APPEND NTK_CFLAGS -D_LARGEFILE_SOURCE -D_LARGEFILE64_SOURCE -D_FILE_OFFSET_BITS=64)
  endif(NOT MSVC)
endif(NTK_OPTION_LARGE_FILE)

#######################################################################
# Create an option whether we want to check for pthreads.
# We must not do it on Windows unless we run under Cygwin, since we
# always use native threads on Windows (even if libpthread is available).

# Note: HAVE_PTHREAD_H has already been determined in resources.cmake
# before this file is included (or set to 0 for WIN32).

if(WIN32 AND NOT CYGWIN)
  # set(HAVE_PTHREAD_H 0) # (see resources.cmake)
  set(NTK_USE_PTHREADS FALSE)
else()
  option(NTK_USE_PTHREADS "use multi-threading with pthreads" ON)
endif(WIN32 AND NOT CYGWIN)

# initialize more variables
set(USE_THREADS 0)
set(HAVE_PTHREAD 0)
set(NTK_PTHREADS_FOUND FALSE)

if(NTK_USE_PTHREADS)

  include(FindThreads)

  if(Threads_FOUND)
    add_definitions("-D_THREAD_SAFE -D_REENTRANT")
    set(USE_THREADS 1)
    set(NTK_THREADS_FOUND TRUE)
  endif(Threads_FOUND)

  if(CMAKE_USE_PTHREADS_INIT AND NOT WIN32)
    set(HAVE_PTHREAD 1)
    if(NOT APPLE)
      set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -pthread")
    endif(NOT APPLE)
    list(APPEND NTK_LDLIBS -lpthread)
    list(APPEND NTK_CFLAGS -D_THREAD_SAFE -D_REENTRANT)
    set(NTK_PTHREADS_FOUND TRUE)
  else()
    set(HAVE_PTHREAD 0)
    set(HAVE_PTHREAD_H 0)
    set(NTK_PTHREADS_FOUND FALSE)
  endif(CMAKE_USE_PTHREADS_INIT AND NOT WIN32)

else(NTK_USE_PTHREADS)

  set(HAVE_PTHREAD_H 0)

endif(NTK_USE_PTHREADS)

set(debug_threads 0) # set to 1 to show debug info
if(debug_threads)
  message("")
  message(STATUS "options.cmake: set debug_threads to 0 to disable the following info:")
  n_debug_var(NTK_USE_PTHREADS)
  n_debug_var(HAVE_PTHREAD)
  n_debug_var(HAVE_PTHREAD_H)
  n_debug_var(NTK_THREADS_FOUND)
  n_debug_var(CMAKE_EXE_LINKER_FLAGS)
  message(STATUS "options.cmake: end of debug_threads info.")
endif(debug_threads)
unset(debug_threads)


#######################################################################
if(X11_Xinerama_FOUND)
  option(NTK_USE_XINERAMA "use lib Xinerama" ON)
endif(X11_Xinerama_FOUND)

if(NTK_USE_XINERAMA)
  set(HAVE_XINERAMA ${X11_Xinerama_FOUND})
  list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${X11_Xinerama_INCLUDE_PATH})
  list(APPEND NTK_LDLIBS -lXinerama)
  set(NTK_XINERAMA_FOUND TRUE)
else()
  set(NTK_XINERAMA_FOUND FALSE)
endif(NTK_USE_XINERAMA)

#######################################################################
if(X11_Xfixes_FOUND)
  option(NTK_USE_XFIXES "use lib Xfixes" ON)
endif(X11_Xfixes_FOUND)

if(NTK_USE_XFIXES)
  set(HAVE_XFIXES ${X11_Xfixes_FOUND})
  list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${X11_Xfixes_INCLUDE_PATH})
  list(APPEND NTK_LDLIBS -lXfixes)
  set(NTK_XFIXES_FOUND TRUE)
else()
  set(NTK_XFIXES_FOUND FALSE)
endif(NTK_USE_XFIXES)

#######################################################################
if(X11_Xcursor_FOUND)
  option(NTK_USE_XCURSOR "use lib Xcursor" ON)
endif(X11_Xcursor_FOUND)

if(NTK_USE_XCURSOR)
  set(HAVE_XCURSOR ${X11_Xcursor_FOUND})
  list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${X11_Xcursor_INCLUDE_PATH})
  list(APPEND NTK_LDLIBS -lXcursor)
  set(NTK_XCURSOR_FOUND TRUE)
else()
  set(NTK_XCURSOR_FOUND FALSE)
endif(NTK_USE_XCURSOR)

#######################################################################
if(X11_Xi_FOUND)
  option(NTK_USE_XINPUT "use lib Xi: touchscreens and pens on X11" ON)
endif(X11_Xi_FOUND)

if(NTK_USE_XINPUT AND X11_Xi_FOUND)
  set(HAVE_XINPUT 1)
  list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${X11_Xi_INCLUDE_PATH})
  list(APPEND NTK_LDLIBS -lXi)
else()
  set(HAVE_XINPUT 0)
endif()

#######################################################################
if(X11_Xft_FOUND)
  option(NTK_USE_XFT "use lib Xft" ON)
  option(NTK_USE_PANGO "use lib Pango" OFF)
  if(NOT NTK_BACKEND_WAYLAND)
    option(NTK_GRAPHICS_CAIRO "all drawing to X11 windows uses Cairo" OFF)
  endif(NOT NTK_BACKEND_WAYLAND)
endif(X11_Xft_FOUND)

# test option compatibility: Cairo for Xlib requires Pango
if(NTK_GRAPHICS_CAIRO)
  unset(NTK_USE_PANGO CACHE)
  set(NTK_USE_PANGO TRUE CACHE BOOL "use lib Pango")
endif(NTK_GRAPHICS_CAIRO)

if(NTK_USE_X11 AND (NTK_USE_PANGO OR NTK_GRAPHICS_CAIRO)) # implies to use PANGOXFT
  set(USE_PANGOXFT true)
endif()

# test option compatibility: Pango requires Xft
if(USE_PANGOXFT)
  if(NOT X11_Xft_FOUND)
    message(STATUS "Pango requires Xft but Xft library or headers could not be found.")
    message(STATUS "Please install Xft development files and try again or disable NTK_USE_PANGO.")
    message(FATAL_ERROR "*** Aborting ***")
  else()
    if(NOT NTK_USE_XFT)
      message(STATUS "Pango requires Xft but usage of Xft was disabled.")
      message(STATUS "Please enable NTK_USE_XFT and try again or disable NTK_USE_PANGO.")
      message(FATAL_ERROR "*** Aborting ***")
    endif(NOT NTK_USE_XFT)
  endif(NOT X11_Xft_FOUND)
endif(USE_PANGOXFT)

#######################################################################
if((X11_Xft_FOUND OR NOT USE_PANGOXFT) AND NTK_USE_PANGO)
  pkg_check_modules(CAIRO IMPORTED_TARGET cairo)
  if(USE_PANGOXFT)
    pkg_check_modules(PANGOXFT IMPORTED_TARGET pangoxft)
  endif(USE_PANGOXFT)
  pkg_check_modules(PANGOCAIRO IMPORTED_TARGET pangocairo)

  if((PANGOXFT_FOUND OR NOT USE_PANGOXFT) AND PANGOCAIRO_FOUND AND CAIRO_FOUND)
    if(USE_PANGOXFT)
      list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${PANGOXFT_INCLUDE_DIRS})
    else()
      list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${PANGOCAIRO_INCLUDE_DIRS})
    endif(USE_PANGOXFT)
    list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${CAIRO_INCLUDE_DIRS})

    find_library(HAVE_LIB_PANGO pango-1.0 ${CMAKE_LIBRARY_PATH})
    mark_as_advanced(HAVE_LIB_PANGO)

    if(USE_PANGOXFT)
      find_library(HAVE_LIB_PANGOXFT pangoxft-1.0 ${CMAKE_LIBRARY_PATH})
      mark_as_advanced(HAVE_LIB_PANGOXFT)
    endif(USE_PANGOXFT)

    find_library(HAVE_LIB_PANGOCAIRO pangocairo-1.0 ${CMAKE_LIBRARY_PATH})
    mark_as_advanced(HAVE_LIB_PANGOCAIRO)

    find_library(HAVE_LIB_CAIRO cairo ${CMAKE_LIBRARY_PATH})
    mark_as_advanced(HAVE_LIB_CAIRO)

    find_library(HAVE_LIB_GOBJECT gobject-2.0 ${CMAKE_LIBRARY_PATH})
    mark_as_advanced(HAVE_LIB_GOBJECT)

    set(USE_PANGO TRUE)

    # add required libraries to ntk-config ...
    if(USE_PANGOXFT)
      list(APPEND NTK_LDLIBS ${PANGOXFT_LDFLAGS})
    endif(USE_PANGOXFT)
    list(APPEND NTK_LDLIBS ${PANGOCAIRO_LDFLAGS})

    # *FIXME* Libraries should not be added explicitly if possible
    if(NTK_BACKEND_WAYLAND AND NTK_USE_LIBDECOR_GTK AND NOT USE_SYSTEM_LIBDECOR)
      list(APPEND NTK_LDLIBS -lgtk-3 -lgdk-3 -lgio-2.0)
    endif()
    if(NTK_BACKEND_X11)
      list(APPEND NTK_LDLIBS -lX11)
      if(X11_Xext_FOUND)                         # static apps need it for windows with a shape
        list(APPEND NTK_LDLIBS -lXext)
      endif()
    endif()

    if(APPLE)
      get_filename_component(PANGO_L_PATH ${HAVE_LIB_PANGO} PATH)
      set(LDFLAGS "${LDFLAGS} -L${PANGO_L_PATH}")
    endif(APPLE)

  else()

    # this covers Debian, Ubuntu, FreeBSD, NetBSD, Darwin
    if(APPLE AND NTK_BACKEND_X11)
      find_file(FINK_PREFIX NAMES /opt/sw /sw)
      if(FINK_PREFIX)
        list(APPEND CMAKE_INCLUDE_PATH  ${FINK_PREFIX}/include)
        list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${FINK_PREFIX}/include/cairo)
        list(APPEND CMAKE_LIBRARY_PATH  ${FINK_PREFIX}/lib)
      endif(FINK_PREFIX)
    endif(APPLE AND NTK_BACKEND_X11)

    find_file(HAVE_PANGO_H pango-1.0/pango/pango.h ${CMAKE_INCLUDE_PATH})
    find_file(HAVE_PANGOXFT_H pango-1.0/pango/pangoxft.h ${CMAKE_INCLUDE_PATH})

    if(HAVE_PANGO_H AND HAVE_PANGOXFT_H)
      find_library(HAVE_LIB_PANGO pango-1.0 ${CMAKE_LIBRARY_PATH})
      find_library(HAVE_LIB_PANGOXFT pangoxft-1.0 ${CMAKE_LIBRARY_PATH})
      if(APPLE)
        set(HAVE_LIB_GOBJECT TRUE)
      else()
        find_library(HAVE_LIB_GOBJECT gobject-2.0 ${CMAKE_LIBRARY_PATH})
      endif(APPLE)
    endif(HAVE_PANGO_H AND HAVE_PANGOXFT_H)

    if(HAVE_LIB_PANGO AND HAVE_LIB_PANGOXFT AND HAVE_LIB_GOBJECT)
      set(USE_PANGO TRUE)
      # remove last 3 components of HAVE_PANGO_H and put in PANGO_H_PREFIX
      get_filename_component(PANGO_H_PREFIX ${HAVE_PANGO_H} PATH)
      get_filename_component(PANGO_H_PREFIX ${PANGO_H_PREFIX} PATH)
      get_filename_component(PANGO_H_PREFIX ${PANGO_H_PREFIX} PATH)

      get_filename_component(PANGOLIB_DIR ${HAVE_LIB_PANGO} PATH)
      # glib.h is usually in ${PANGO_H_PREFIX}/glib-2.0/ ...
      find_path(GLIB_H_PATH glib.h
                PATHS ${PANGO_H_PREFIX}/glib-2.0
                      ${PANGO_H_PREFIX}/glib/glib-2.0)
      list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${PANGO_H_PREFIX}/pango-1.0 ${GLIB_H_PATH} ${PANGOLIB_DIR}/glib-2.0/include)

      # *FIXME* Libraries should not be added explicitly if possible
      list(APPEND NTK_LDLIBS -lpango-1.0 -lpangoxft-1.0 -lgobject-2.0)

    endif(HAVE_LIB_PANGO AND HAVE_LIB_PANGOXFT AND HAVE_LIB_GOBJECT)
  endif((PANGOXFT_FOUND OR NOT USE_PANGOXFT) AND PANGOCAIRO_FOUND AND CAIRO_FOUND)

  if(USE_PANGO AND (NTK_GRAPHICS_CAIRO OR NTK_BACKEND_WAYLAND))
    set(NTK_USE_CAIRO 1)
    # n_debug_var(NTK_USE_CAIRO)
  endif()

endif((X11_Xft_FOUND OR NOT USE_PANGOXFT) AND NTK_USE_PANGO)

if(NTK_BACKEND_WAYLAND)

  # Note: Disable NTK_USE_LIBDECOR_GTK to get cairo titlebars rather than GTK
  if(NTK_USE_LIBDECOR_GTK AND NOT USE_SYSTEM_LIBDECOR)
    pkg_check_modules(GTK IMPORTED_TARGET gtk+-3.0)
    if(GTK_FOUND)
      list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${GTK_INCLUDE_DIRS})
    else()
      message(WARNING "Installation of the development files for the GTK library "
      "(e.g., libgtk-3-dev) is recommended when using the gnome desktop.")
    endif(GTK_FOUND)
  endif(NTK_USE_LIBDECOR_GTK AND NOT USE_SYSTEM_LIBDECOR)

endif()

if(NTK_USE_XFT)
  set(USE_XFT X11_Xft_FOUND)
  list(APPEND NTK_LDLIBS -lXft)
  set(NTK_XFT_FOUND TRUE)
  if(APPLE AND NTK_BACKEND_X11)
    find_library(LIB_fontconfig fontconfig "/opt/X11/lib")
  endif()
else()
  set(NTK_XFT_FOUND FALSE)
endif(NTK_USE_XFT)

#######################################################################
if(X11_Xrender_FOUND)
  option(NTK_USE_XRENDER "use lib Xrender" ON)
endif(X11_Xrender_FOUND)

if(NTK_USE_XRENDER)
  set(HAVE_XRENDER ${X11_Xrender_FOUND})
  if(HAVE_XRENDER)
    list(APPEND NTK_BUILD_INCLUDE_DIRECTORIES ${X11_Xrender_INCLUDE_PATH})
    list(APPEND NTK_LDLIBS -lXrender)
    set(NTK_XRENDER_FOUND TRUE)
  else(HAVE_XRENDER)
    set(NTK_XRENDER_FOUND FALSE)
  endif(HAVE_XRENDER)
else(NTK_USE_XRENDER)
  set(NTK_XRENDER_FOUND FALSE)
endif(NTK_USE_XRENDER)

#######################################################################
set(NTK_NO_PRINT_SUPPORT FALSE)
if(X11_FOUND AND NOT NTK_OPTION_PRINT_SUPPORT)
  set(NTK_NO_PRINT_SUPPORT TRUE)
endif(X11_FOUND AND NOT NTK_OPTION_PRINT_SUPPORT)
#######################################################################

#######################################################################
set(NTK_CFG_NO_FILESYSTEM_SUPPORT TRUE)
if(NTK_OPTION_FILESYSTEM_SUPPORT)
  set(NTK_CFG_NO_FILESYSTEM_SUPPORT FALSE)
endif(NTK_OPTION_FILESYSTEM_SUPPORT)
#######################################################################

#######################################################################
option(CMAKE_SUPPRESS_REGENERATION "suppress rules to re-run CMake on rebuild" OFF)
mark_as_advanced(CMAKE_SUPPRESS_REGENERATION)

#######################################################################
# Clean up ...

# *** FIXME *** Do we need all these variables ?

list(REMOVE_DUPLICATES NTK_BUILD_INCLUDE_DIRECTORIES)
list(REMOVE_DUPLICATES NTK_IMAGE_INCLUDE_DIRECTORIES)
list(REMOVE_DUPLICATES NTK_IMAGE_LIBRARIES)

#######################################################################
# Debugging ...

if(DEBUG_OPTIONS_CMAKE)
  message(STATUS "") # empty line
  n_debug_var(WIN32)
  n_debug_var(LIBS)
  n_debug_var(GLLIBS)
  n_debug_var(NTK_LDLIBS)
  n_debug_var(OPENGL_FOUND)
  n_debug_var(OPENGL_INCLUDE_DIR)
  n_debug_var(OPENGL_LIBRARIES)
  n_debug_var(CMAKE_MSVC_RUNTIME_LIBRARY)
  message("--- bundled libraries ---")
  n_debug_var(NTK_USE_SYSTEM_LIBJPEG)
  n_debug_var(NTK_USE_SYSTEM_LIBPNG)
  n_debug_var(NTK_USE_SYSTEM_ZLIB)
  n_debug_var(NTK_USE_BUNDLED_JPEG)
  n_debug_var(NTK_USE_BUNDLED_PNG)
  n_debug_var(NTK_USE_BUNDLED_ZLIB)

  message(STATUS "--- *FIXME* include directories ---")
  n_debug_var(NTK_BUILD_INCLUDE_DIRECTORIES)
  n_debug_var(NTK_IMAGE_INCLUDE_DIRECTORIES)

  message("--- X11 ---")
  n_debug_var(X11_FOUND)
  n_debug_var(X11_INCLUDE_DIR)
  n_debug_var(X11_LIBRARIES)
  n_debug_var(X11_X11_LIB)
  n_debug_var(X11_X11_INCLUDE_PATH)
  n_debug_var(X11_Xft_INCLUDE_PATH)
  n_debug_var(X11_Xft_LIB)
  n_debug_var(X11_Xft_FOUND)
  n_debug_var(PATH_TO_XLIBS)
  message(STATUS "[** end of options.cmake **]")
endif(DEBUG_OPTIONS_CMAKE)
unset(DEBUG_OPTIONS_CMAKE)
