#
# CMakeLists.txt to build nuid for the NTK project using CMake (www.cmake.org)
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

# Targets that will be installed: nuid, nuid-shared, and nuid-cmd (Windows only)
set(TARGETS "")
# Targets that will be installed *and* "exported" as targets in CMake config file
set(EXPORTS "")

# Defaults to be used and potentially modified later

set(BACKEND_APPLE FALSE)        # FIXME: should be global, e.g. NTK_BACKEND_APPLE
set(ICON_NAME "")
set(ICON_PATH "")
set(SUFFIX "UNIX")              # suffix for platform specific source files

# platform specific settings

if(APPLE AND NOT NTK_BACKEND_X11)    # macOS "native"
  set(BACKEND_APPLE TRUE)
  set(ICON_NAME nuid.icns)
  set(ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/icons/${ICON_NAME}")
elseif(WIN32)
  set(SUFFIX "WIN32")
endif()

# This macro is used to avoid duplicate code to create executable programs.
# This must be a macro because it changes at least one global variable: TARGETS.
# This macro also uses some (local) variables defined above.
# In the future this might be converted to a function to avoid side effects.
#
# Parameters:
#  - TARGET       target name, e.g. 'nuid', 'nuid-cmd', 'nuid-shared', ...
#  - GUI          TRUE (GUI) or FALSE (command-line)
#  - SOURCES      source files
#  - LIBS         link libraries
#  - EXPORT_NAME  should be the same as TARGET, unless there are reasons...
#  - EXPORT       TRUE if "exported" in config file, FALSE if not
#  - (others)     see local variables defined above !

macro(make_target TARGET GUI SOURCES LIBS EXPORT_NAME EXPORT)

  if(ICON_PATH)
    list(APPEND SOURCES ${ICON_PATH}) # macOS only
  endif()

  # message(STATUS "[nuid] make_target ${TARGET} GUI:${GUI} ${SOURCES} ${LIBS} NAME:${EXPORT_NAME} EXPORT:${EXPORT}")

  # Options WIN32 and MACOSX_BUNDLE build a Windows GUI program or macOS bundle,
  # respectively. Both options are ignored on other platforms.

  if(${GUI})
    add_executable(${TARGET} WIN32 MACOSX_BUNDLE ${SOURCES})
  else()
    add_executable(${TARGET} ${SOURCES})
  endif(${GUI})

  if(${EXPORT})
    list(APPEND EXPORTS ${TARGET})
  else()
    list(APPEND TARGETS ${TARGET})
  endif()

  if(BACKEND_APPLE)

    # set bundle properties
    set_target_properties(${TARGET} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/${TARGET}.plist"
      MACOSX_BUNDLE_SHORT_VERSION_STRING ${NTK_VERSION})
    set_target_properties(${TARGET} PROPERTIES MACOSX_BUNDLE_ICON_FILE ${ICON_NAME})
    set_target_properties(${TARGET} PROPERTIES XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.ntk.${TARGET}")

    # install command line tool
    install(PROGRAMS $<TARGET_FILE:${TARGET}>
            DESTINATION ${NTK_BINDIR})

    # create macOS bundle wrapper script

    set(WRAPPER "${EXECUTABLE_OUTPUT_PATH}/${CMAKE_CFG_INTDIR}/${TARGET}")
    add_custom_command(
      TARGET ${TARGET} POST_BUILD
      COMMAND cp ${NTK_SOURCE_DIR}/cmake/macOS-bundle-wrapper.in ${WRAPPER}
      COMMAND chmod u+x,g+x,o+x ${WRAPPER}
      BYPRODUCTS ${WRAPPER}
      VERBATIM
    )
    unset(WRAPPER)

  endif(BACKEND_APPLE)

  target_link_libraries(${TARGET} PRIVATE ${LIBS})
  set_target_properties(${TARGET} PROPERTIES EXPORT_NAME ${EXPORT_NAME})

endmacro(make_target TARGET GUI SOURCES LIBS EXPORT_NAME EXPORT)


# Main source and header files used for the executable because macOS (Xcode)
# needs at least one source file (main.cxx) to link the main program properly

set(MAIN_FILES nuid.cxx nuid.h)

# Source files for 'nuid-lib': all source files except ${MAIN_FILES}

set(CPPFILES
  CodeEditor.cxx
  StyleParse.cxx
  Fd_Snap_Action.cxx
  N_Function_Type.cxx
  N_Grid_Type.cxx
  N_Group_Type.cxx
  N_Menu_Type.cxx
  N_Type.cxx
  N_Widget_Type.cxx
  N_Window_Type.cxx
  N_Button_Type.cxx
  Nuid_Image.cxx
  about_panel.cxx
  align_widget.cxx
  settings_panel.cxx
  autodoc.cxx
  code.cxx
  custom_widgets.cxx
  factory.cxx
  file.cxx
  nuid_filename.cxx
  function_panel.cxx
  mergeback.cxx
  pixmaps.cxx
  shell_command.cxx
  codeview_panel.cxx
  template_panel.cxx
  undo.cxx
  widget_browser.cxx
  widget_panel.cxx
  icons.cxx
  preview.cxx
  starters.cxx
  workspace.cxx
  ExternalCodeEditor_${SUFFIX}.cxx
)

# List header files in Apple's Xcode IDE

set(HEADERFILES
  CodeEditor.h
  Fd_Snap_Action.h
  N_Function_Type.h
  N_Grid_Type.h
  N_Group_Type.h
  N_Menu_Type.h
  N_Type.h
  N_Widget_Type.h
  N_Window_Type.h
  N_Button_Type.h
  Nuid_Image.h
  StyleParse.h
  about_panel.h
  align_widget.h
  settings_panel.h
  autodoc.h
  code.h
  comments.h
  custom_widgets.h
  factory.h
  file.h
  function_panel.h
  mergeback.h
  print_panel.h
  pixmaps.h
  shell_command.h
  codeview_panel.h
  template_panel.h
  undo.h
  widget_browser.h
  widget_panel.h
  icons.h
  workspace.h
  ExternalCodeEditor_${SUFFIX}.h
)

source_group("Header Files" FILES ${HEADERFILES})

# Build a local object library to avoid compiling all source files
# multiple times for all nuid targets on Windows (nuid + nuid-cmd).

add_library(nuid-lib OBJECT EXCLUDE_FROM_ALL)
target_sources(nuid-lib PRIVATE ${CPPFILES} ${HEADERFILES})
target_include_directories(nuid-lib PUBLIC .)
target_link_libraries(nuid-lib PUBLIC ntk::images)

# Build targets

make_target(nuid TRUE "${MAIN_FILES}" nuid-lib nuid TRUE)

# Build the console app on Windows
# This is done for all Windows targets, even if cross-compiling.

if(WIN32)
  make_target(nuid-cmd FALSE "${MAIN_FILES}" nuid-lib nuid-cmd TRUE)
  set(NTK_NUID_EXECUTABLE ntk::nuid-cmd)
else()
  set(NTK_NUID_EXECUTABLE ntk::nuid)
endif()

# Add the "shared" executable (linked against the shared NTK libs).
# Note 1: only the GUI version is built as "shared" executable.
# Note 2: For MSVC we need the special object library 'call_main'.

if(NTK_BUILD_SHARED_LIBS)

  add_library(nuid-lib-shared OBJECT EXCLUDE_FROM_ALL)
  target_sources(nuid-lib-shared PRIVATE ${CPPFILES} ${HEADERFILES})
  target_include_directories(nuid-lib-shared PUBLIC .)
  if(MSVC)
    target_link_libraries(nuid-lib-shared PUBLIC ntk::ntk-shared)
  else()
    target_link_libraries(nuid-lib-shared PUBLIC ntk::images-shared)
  endif(MSVC)

  if(MSVC)
    make_target(nuid-shared TRUE "${MAIN_FILES}" "nuid-lib-shared;call_main" nuid-shared FALSE)
  else()
    make_target(nuid-shared TRUE "${MAIN_FILES}" nuid-lib-shared nuid-shared FALSE)
  endif()

  # experimental
  # if(NOT WIN32)
  #   set(NTK_NUID_EXECUTABLE ntk::nuid-shared)
  #   message(STATUS "** experimental ** NTK_NUID_EXECUTABLE = ${NTK_NUID_EXECUTABLE}")
  # endif()

endif(NTK_BUILD_SHARED_LIBS)

# export the variable NTK_NUID_EXECUTABLE to the parent scope

set(NTK_NUID_EXECUTABLE "${NTK_NUID_EXECUTABLE}" PARENT_SCOPE)

# Create aliases for all targets

foreach(tgt ${TARGETS} ${EXPORTS})
  add_executable(ntk::${tgt} ALIAS ${tgt})
endforeach()

# Install the GUI and (on Windows only) the commandline tool 'nuid-cmd'
# message(STATUS "[nuid] INSTALL + EXPORT: ${EXPORTS}")
# message(STATUS "[nuid] INSTALL - only  : ${TARGETS}")

if(EXPORTS)
  install(TARGETS ${EXPORTS}
          EXPORT  NTK-Targets
          RUNTIME DESTINATION ${NTK_BINDIR}
          LIBRARY DESTINATION ${NTK_LIBDIR}
          ARCHIVE DESTINATION ${NTK_LIBDIR}
          BUNDLE  DESTINATION ${NTK_BINDIR} # macOS: bundles
  )
endif()

if(TARGETS)
  install(TARGETS ${TARGETS}
          RUNTIME DESTINATION ${NTK_BINDIR}
          LIBRARY DESTINATION ${NTK_LIBDIR}
          ARCHIVE DESTINATION ${NTK_LIBDIR}
          BUNDLE  DESTINATION ${NTK_BINDIR} # macOS: bundles
  )
endif()

# Install desktop files

if(UNIX)
  install(FILES nuid.desktop
    DESTINATION ${NTK_DATADIR}/applications
  )
  # Install mime-type file(x-nuid.desktop method is deprecated)
  install(FILES nuid.xml
    DESTINATION ${NTK_DATADIR}/mime/packages
  )

  # Install desktop icons
  foreach(icon 32 48 64 128)
    install(FILES icons/nuid-${icon}.png
      DESTINATION ${NTK_DATADIR}/icons/hicolor/${icon}x${icon}/apps
      RENAME nuid.png
    )
  endforeach()
endif(UNIX)
