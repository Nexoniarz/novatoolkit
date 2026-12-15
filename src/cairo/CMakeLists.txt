#
# CMakeLists.txt to build a dummy Cairo library for the NTK project using CMake
#
# Copyright 1998-2023 by Bill Spitzak and others.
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

########################################################################
# Note: since NTK 1.4.0 N_Cairo_Window support [1] is included in
# libntk and libntk_cairo is no longer necessary. This directory is
# used to build an "empty" dummy library for backwards compatibility,
# just in case users expect it to exist.
# ----------------------------------------------------------------------
# The entire 'cairo' folder will be removed in a later NTK release.
########################################################################

# Build dummy ntk_cairo library

set(cairo_SRCS cairo_dummy.c)

n_add_library(ntk_cairo STATIC "${cairo_SRCS}")
target_link_libraries(ntk_cairo PUBLIC ntk::ntk)

# Build shared dummy library(optional)

if(NTK_BUILD_SHARED_LIBS)

  n_add_library(ntk_cairo SHARED "${cairo_SRCS}")
  target_link_libraries(ntk_cairo-shared PUBLIC ntk::ntk-shared)

endif(NTK_BUILD_SHARED_LIBS)

set(NTK_LIBRARIES ${NTK_LIBRARIES} PARENT_SCOPE)
set(NTK_LIBRARIES_SHARED ${NTK_LIBRARIES_SHARED} PARENT_SCOPE)
