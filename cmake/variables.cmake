#
# This file sets variables for common use in export.cmake and install.cmake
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

set(DEBUG_VARIABLES_CMAKE 0)
if(DEBUG_VARIABLES_CMAKE)
  message(STATUS "[** variables.cmake **]")
  n_debug_var(HAVE_DLSYM)
  n_debug_var(CMAKE_DL_LIBS)
  n_debug_var(CMAKE_EXE_LINKER_FLAGS)
  n_debug_var(LDFLAGS)
  n_debug_var(GLLIBS)
  n_debug_var(IMAGELIBS)
  n_debug_var(STATICIMAGELIBS)
  n_debug_var(NTK_LDLIBS)
  n_debug_var(LIB_jpeg)
  n_debug_var(LIB_png)
  n_debug_var(LIB_zlib)
  n_debug_var(NTK_LIBRARIES)
endif(DEBUG_VARIABLES_CMAKE)

#######################################################################
# add several libraries
# FIXME: libraries may need reordering.
# FIXME: check fontconfig conditions (only if Xft is used or ...)

if(WIN32)
  list(APPEND NTK_LDLIBS -lole32 -loleaut32 -luuid -lcomctl32 -lws2_32 -lwinspool)
elseif(APPLE AND NOT NTK_BACKEND_X11)
  list(APPEND NTK_LDLIBS ${NTK_COCOA_FRAMEWORKS})
elseif(NTK_BACKEND_WAYLAND)
  foreach(_lib WLDCURSOR WLDCLIENT XKBCOMMON)
    list(APPEND NTK_LDLIBS "${${_lib}_LDFLAGS}")
  endforeach()
  if(NTK_USE_DBUS AND DBUS_FOUND)
    list(APPEND NTK_LDLIBS "${DBUS_LDFLAGS}")
  endif()
  if(USE_SYSTEM_LIBDECOR)
    list(APPEND NTK_LDLIBS ${SYSTEM_LIBDECOR_LDFLAGS})
  endif(USE_SYSTEM_LIBDECOR)
else()
  list(APPEND NTK_LDLIBS -lm)
endif(WIN32)

if(LIB_fontconfig)
  list(APPEND NTK_LDLIBS -lfontconfig)
endif(LIB_fontconfig)

# add "-ldl" or whatever is necessary according to CMake (CMAKE_DL_LIBS)
if(HAVE_DLSYM)
  foreach(LIB ${CMAKE_DL_LIBS})
    list(APPEND NTK_LDLIBS "-l${LIB}")
  endforeach()
endif(HAVE_DLSYM)

#######################################################################
# Set variables for ntk-config (generated from ntk-config.in)
#######################################################################

# Variables in ntk-config.in (@VAR@) are used in configure(.ac)
# and in CMake so their names and usage must be synchronized.
# CMake generates two instances of ntk-config, one that can be used
# directly in the build tree (see export.cmake) and one that is copied
# to the installation directory (see install.cmake). Common variables
# should be set here, whereas variables with different values should
# be set in install.cmake or export.cmake, respectively.

if(WIN32)
  set(LDFLAGS "${CMAKE_EXE_LINKER_FLAGS} -mwindows")
endif()

set(IMAGELIBS)
set(STATICIMAGELIBS)

if(NTK_USE_BUNDLED_JPEG)
  list(APPEND IMAGELIBS -lntk_jpeg)
  list(APPEND STATICIMAGELIBS \$libdir/libntk_jpeg.a)
else()
  if(LIB_jpeg)
    # n_debug_var(LIB_jpeg)
    list(APPEND IMAGELIBS ${LIB_jpeg})
    list(APPEND STATICIMAGELIBS ${LIB_jpeg})
  endif(LIB_jpeg)
endif(NTK_USE_BUNDLED_JPEG)

if(NTK_USE_BUNDLED_PNG)
  list(APPEND IMAGELIBS -lntk_png)
  list(APPEND STATICIMAGELIBS \$libdir/libntk_png.a)
else()
  if(LIB_png)
    # n_debug_var(LIB_png)
    list(APPEND IMAGELIBS ${LIB_png})
    list(APPEND STATICIMAGELIBS ${LIB_png})
  endif(LIB_png)
endif(NTK_USE_BUNDLED_PNG)

if(NTK_USE_BUNDLED_ZLIB)
  list(APPEND IMAGELIBS -lntk_z)
  list(APPEND STATICIMAGELIBS \$libdir/libntk_z.a)
else()
  if(LIB_zlib)
    list(APPEND IMAGELIBS ${LIB_zlib})
    list(APPEND STATICIMAGELIBS ${LIB_zlib})
  endif(LIB_zlib)
endif(NTK_USE_BUNDLED_ZLIB)

# remove duplicates from CMake "list" variables for ntk-config

list(REMOVE_DUPLICATES GLLIBS)
list(REMOVE_DUPLICATES NTK_LDLIBS)
list(REMOVE_DUPLICATES IMAGELIBS)
list(REMOVE_DUPLICATES STATICIMAGELIBS)

# convert CMake lists to strings with spaces for ntk-config

string(REPLACE ";" " " GLLIBS           "${GLLIBS}")
string(REPLACE ";" " " LIBS             "${NTK_LDLIBS}")
string(REPLACE ";" " " IMAGELIBS        "${IMAGELIBS}")
string(REPLACE ";" " " STATICIMAGELIBS  "${STATICIMAGELIBS}")

#######################################################################
set(CC ${CMAKE_C_COMPILER})
set(CXX ${CMAKE_CXX_COMPILER})

set(ARCHFLAGS ${NTK_ARCHFLAGS})

string(TOUPPER "${CMAKE_BUILD_TYPE}" BUILD_UPPER)
if(${BUILD_UPPER})
  set(CFLAGS "${CMAKE_C_FLAGS_${BUILD_UPPER}} ${CFLAGS}")
endif(${BUILD_UPPER})

set(CFLAGS "${NTK_OPTION_OPTIM} ${CMAKE_C_FLAGS} ${CFLAGS}")
foreach(arg ${NTK_CFLAGS})
  set(CFLAGS "${CFLAGS} ${arg}")
endforeach(arg ${NTK_CFLAGS})

set(CXXFLAGS "${CFLAGS}")

if(${CMAKE_SYSTEM_NAME} STREQUAL "AIX")
    set(SHAREDSUFFIX "_s")
else()
    set(SHAREDSUFFIX "")
endif(${CMAKE_SYSTEM_NAME} STREQUAL "AIX")

if(DEBUG_VARIABLES_CMAKE)
  message(STATUS "") # empty line
  n_debug_var(HAVE_DLSYM)
  n_debug_var(CMAKE_DL_LIBS)
  n_debug_var(CMAKE_EXE_LINKER_FLAGS)
  n_debug_var(LDFLAGS)
  n_debug_var(NTK_LDLIBS)
  n_debug_var(LIBS)
  n_debug_var(GLLIBS)
  n_debug_var(IMAGELIBS)
  n_debug_var(STATICIMAGELIBS)
  n_debug_var(LIB_jpeg)
  n_debug_var(LIB_png)
  n_debug_var(LIB_zlib)
  n_debug_var(NTK_LIBRARIES)
  message(STATUS "[** end of variables.cmake **]")
endif(DEBUG_VARIABLES_CMAKE)
unset(DEBUG_VARIABLES_CMAKE)
