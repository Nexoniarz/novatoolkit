#
# CMakeLists.txt to build the NTK library using CMake (www.cmake.org)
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

# Local macro to check existence of a required file with warning message
#
# In:  FILENAME (string): File to search
# Out: WARN     (string): *Name* of a variable that is set to true if NOT found
#
# Set variable ${WARN} to FALSE before calling this macro

macro(n_check_required_file WARN FILENAME)
  if(NOT EXISTS ${FILENAME})
    message("*** Required file not found: ${FILENAME} ***")
    set(${WARN} TRUE)
  endif()
endmacro(n_check_required_file WARN FILENAME)

set(CPPFILES
  Ntk.cxx
  N_Adjuster.cxx
  N_Bitmap.cxx
  N_Browser.cxx
  N_Browser_.cxx
  N_Browser_load.cxx
  N_Box.cxx
  N_Button.cxx
  N_Chart.cxx
  N_Check_Browser.cxx
  N_Check_Button.cxx
  N_Choice.cxx
  N_Clock.cxx
  N_Color_Chooser.cxx
  N_Copy_Surface.cxx
  N_Counter.cxx
  N_Device.cxx
  N_Dial.cxx
  N_Double_Window.cxx
  N_File_Browser.cxx
  N_File_Chooser.cxx
  N_File_Chooser2.cxx
  N_File_Icon.cxx
  N_File_Input.cxx
  N_Flex.cxx
  N_Graphics_Driver.cxx
  N_Glass.cxx
  N_Grid.cxx
  N_Group.cxx
  N_Help_View.cxx
  N_Image.cxx
  N_Image_Surface.cxx
  N_Input.cxx
  N_Input_.cxx
  N_Input_Choice.cxx
  N_Int_Vector.cxx
  N_Light_Button.cxx
  N_Menu.cxx
  N_Menu_.cxx
  N_Menu_Bar.cxx
  N_Menu_Button.cxx
  N_Menu_Window.cxx
  N_Menu_add.cxx
  N_Menu_global.cxx
  N_Message.cxx
  N_Multi_Label.cxx
  N_Native_File_Chooser.cxx
  N_Overlay_Window.cxx
  N_Pack.cxx
  N_Paged_Device.cxx
  N_Pixmap.cxx
  N_Positioner.cxx
  N_Preferences.cxx
  N_Printer.cxx
  N_Progress.cxx
  N_Repeat_Button.cxx
  N_Return_Button.cxx
  N_Roller.cxx
  N_Round_Button.cxx
  N_Scheme.cxx
  N_Scheme_Choice.cxx
  N_Screen_Driver.cxx
  N_Scroll.cxx
  N_Scrollbar.cxx
  N_Shared_Image.cxx
  N_Shortcut_Button.cxx
  N_Single_Window.cxx
  N_Slider.cxx
  N_Spinner.cxx
  N_String.cxx
  N_Sys_Menu_Bar.cxx
  N_System_Driver.cxx
  N_Table.cxx
  N_Table_Row.cxx
  N_Tabs.cxx
  N_Terminal.cxx
  N_Text_Buffer.cxx
  N_Text_Display.cxx
  N_Text_Editor.cxx
  N_Tile.cxx
  N_Tiled_Image.cxx
  N_Timeout.cxx
  N_Tooltip.cxx
  N_Tree.cxx
  N_Tree_Item_Array.cxx
  N_Tree_Item.cxx
  N_Tree_Prefs.cxx
  N_Valuator.cxx
  N_Value_Input.cxx
  N_Value_Output.cxx
  N_Value_Slider.cxx
  N_Widget.cxx
  N_Widget_Surface.cxx
  N_Window.cxx
  N_Window_Driver.cxx
  N_Window_fullscreen.cxx
  N_Window_hotspot.cxx
  N_Window_iconize.cxx
  N_Wizard.cxx
  N_XBM_Image.cxx
  N_XPM_Image.cxx
  N_abort.cxx
  N_add_idle.cxx
  N_arg.cxx
  N_compose.cxx
  N_display.cxx
  N_get_system_colors.cxx
  N_grab.cxx
  N_lock.cxx
  N_own_colormap.cxx
  N_visual.cxx
  filename_absolute.cxx
  filename_expand.cxx
  filename_ext.cxx
  filename_isdir.cxx
  filename_list.cxx
  filename_match.cxx
  filename_setext.cxx
  n_arc.cxx
  n_ask.cxx
  n_boxtype.cxx
  n_color.cxx
  n_contrast.cxx
  n_cursor.cxx
  n_curve.cxx
  n_diamond_box.cxx
  n_draw.cxx
  n_draw_arrow.cxx
  n_draw_pixmap.cxx
  n_encoding_latin1.cxx
  n_encoding_mac_roman.cxx
  n_engraved_label.cxx
  n_file_dir.cxx
  n_font.cxx
  n_gleam.cxx
  n_relief_boxes.cxx
  n_relief_export.cxx
  n_relief_portal.cxx
  n_relief_windows.cxx
  N_Relief.cxx
  N_Theme.cxx
  n_theme_file.cxx
  n_theme_parts.cxx
  N_Color_Button.cxx
  N_Dock.cxx
  N_Segmented.cxx
  N_Slider_Field.cxx
  n_natural_size.cxx
  n_layout.cxx
  N_Motion.cxx
  N_Accessible.cxx
  N_Notify.cxx
  n_icon_theme.cxx
  n_atspi.cxx
  n_touch.cxx
  n_a11y_objects.cxx
  n_field.cxx
  n_uia.cxx
  N_Avatar.cxx
  N_Badge.cxx
  N_Card.cxx
  N_Chip.cxx
  N_Nav.cxx
  N_Header_Bar.cxx
  N_Search_Input.cxx
  N_Toast.cxx
  N_Action.cxx
  N_Undo_Stack.cxx
  N_Command_Palette.cxx
  N_Data_View.cxx
  N_Calendar.cxx
  N_Language.cxx
  N_Popover.cxx
  N_Rich_Editor.cxx
  N_Model.cxx
  N_Split_View.cxx
  N_Shell_Window.cxx
  N_Task.cxx
  n_gtk.cxx
  n_labeltype.cxx
  n_line_layout.cxx
  n_open_uri.cxx
  n_oval_box.cxx
  n_overlay.cxx
  n_oxy.cxx
  n_plastic.cxx
  n_read_image.cxx
  n_rect.cxx
  n_round_box.cxx
  n_rounded_box.cxx
  n_set_font.cxx
  n_scroll_area.cxx
  n_shadow_box.cxx
  n_shortcut.cxx
  n_show_colormap.cxx
  n_string_functions.cxx
  n_symbols.cxx
  n_utf8.cxx
  n_vertex.cxx
  print_button.cxx
  screen_xywh.cxx
)

if(NTK_HAVE_CAIRO) # NTK_OPTION_CAIRO_WINDOW or NTK_OPTION_CAIRO_EXT
  list(APPEND CPPFILES N_Cairo.cxx)
endif()

# find all header files in source directory <NTK/...>
file(GLOB
  HEADER_FILES
  "../NTK/*.[hH]"
)

# add generated header files in build directory
list(APPEND HEADER_FILES
  ${CMAKE_CURRENT_BINARY_DIR}/../NTK/n_config.h
  ${CMAKE_CURRENT_BINARY_DIR}/../config.h
)

if(NOT ANDROID AND NOT IOS)                      # there all windows are pictures already
  list(APPEND CPPFILES N_Layer.cxx)
endif()

set(GL_HEADER_FILES)  # FIXME: not (yet?) defined

if(NTK_USE_X11 AND NOT NTK_OPTION_PRINT_SUPPORT)
  set(PSFILES)
else()
  set(PSFILES
    drivers/PostScript/N_PostScript.cxx
    drivers/PostScript/N_PostScript_image.cxx
  )
endif(NTK_USE_X11 AND NOT NTK_OPTION_PRINT_SUPPORT)

set(DRIVER_FILES)

if(IOS)

  set(DRIVER_FILES
    drivers/Posix/N_Posix_System_Driver.cxx
    drivers/Posix/N_Posix_Printer_Driver.cxx
    drivers/Unix/N_Unix_System_Driver.cxx
    drivers/Unix/N_Unix_Screen_Driver.cxx
    drivers/Mobile/N_Mobile_Screen_Driver.cxx
    drivers/Mobile/N_Mobile_Window_Driver.cxx
    drivers/Mobile/n_mobile.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_color.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_rect.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_font.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_vertex.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_image.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_arci.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_line_style.cxx
    drivers/Quartz/N_Quartz_Image_Surface_Driver.cxx
    drivers/Quartz/n_apple_keys.cxx
    drivers/Quartz/n_plex.cxx
    drivers/UIKit/N_UIKit_Graphics_Driver.cxx
    N_Native_File_Chooser_NTK.cxx
  )
  set(DRIVER_HEADER_FILES
    drivers/Mobile/n_canvas.h
    drivers/Mobile/n_mobile.h
    drivers/Mobile/N_Mobile_Screen_Driver.H
    drivers/Mobile/N_Mobile_Window_Driver.H
    drivers/Quartz/N_Font.H
    drivers/Quartz/n_plex.h
    drivers/Quartz/n_quartz.h
    drivers/Quartz/N_Quartz_Graphics_Driver.H
    drivers/Quartz/N_Quartz_Image_Surface_Driver.H
    drivers/UIKit/n_uikit.h
    drivers/UIKit/N_UIKit_Graphics_Driver.H
  )

elseif(ANDROID)

  set(DRIVER_FILES
    drivers/Posix/N_Posix_System_Driver.cxx
    drivers/Posix/N_Posix_Printer_Driver.cxx
    drivers/Unix/N_Unix_System_Driver.cxx
    drivers/Unix/N_Unix_Screen_Driver.cxx
    drivers/Android/N_Android_Graphics_Driver.cxx
    drivers/Mobile/N_Mobile_Screen_Driver.cxx
    drivers/Mobile/N_Mobile_Window_Driver.cxx
    drivers/Mobile/n_mobile.cxx
    drivers/Android/n_android_a11y.cxx
    drivers/Android/n_android_jni.cxx
    drivers/Android/n_android_notify.cxx
    drivers/Android/n_android_platform.cxx
    N_Native_File_Chooser_NTK.cxx
  )
  set(DRIVER_HEADER_FILES
    drivers/Android/n_android.h
    drivers/Mobile/n_canvas.h
    drivers/Mobile/n_mobile.h
    drivers/Android/N_Android_Graphics_Driver.H
    drivers/Mobile/N_Mobile_Screen_Driver.H
    drivers/Mobile/N_Mobile_Window_Driver.H
  )

elseif(NTK_USE_X11 AND NOT NTK_BACKEND_WAYLAND)

  # X11 (including APPLE with X11)

  set(DRIVER_FILES
    drivers/Posix/N_Posix_Printer_Driver.cxx
    drivers/X11/N_X11_Screen_Driver.cxx
    drivers/X11/N_X11_Window_Driver.cxx
    drivers/X11/n_x11_input.cxx
    drivers/Posix/N_Posix_System_Driver.cxx
    drivers/Unix/N_Unix_System_Driver.cxx
    drivers/Unix/N_Unix_Screen_Driver.cxx
    drivers/Xlib/N_Xlib_Copy_Surface_Driver.cxx
    drivers/Xlib/N_Xlib_Image_Surface_Driver.cxx
    drivers/X11/n_X11_platform_init.cxx
    N_x.cxx
    n_dnd_x.cxx
    N_Native_File_Chooser_NTK.cxx
    N_Native_File_Chooser_GTK.cxx
    N_get_key.cxx
  )

    list(APPEND DRIVER_FILES
      N_Native_File_Chooser_Kdialog.cxx
      N_Native_File_Chooser_Zenity.cxx
      N_Native_File_Chooser_Portal.cxx)

  if(NTK_USE_CAIRO)
    list(APPEND DRIVER_FILES
      drivers/Cairo/N_Cairo_Graphics_Driver.cxx
      drivers/Cairo/N_X11_Cairo_Graphics_Driver.cxx
    )
  else()
    if(USE_XFT)
      list(APPEND DRIVER_FILES
        drivers/Xlib/N_Xlib_Graphics_Driver_font_xft.cxx
      )
      if(USE_PANGO)
        list(APPEND DRIVER_FILES drivers/Cairo/N_Cairo_Graphics_Driver.cxx)
      endif(USE_PANGO)
    else()
      list(APPEND DRIVER_FILES
        drivers/Xlib/N_Xlib_Graphics_Driver_font_x.cxx
      )
    endif(USE_XFT)
    list(APPEND DRIVER_FILES
      drivers/Xlib/N_Xlib_Graphics_Driver.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_arci.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_color.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_image.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_line_style.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_rect.cxx
      drivers/Xlib/N_Xlib_Graphics_Driver_vertex.cxx
    )
  endif(NTK_USE_CAIRO)

  set(DRIVER_HEADER_FILES
    drivers/Posix/N_Posix_System_Driver.H
    drivers/X11/N_X11_Screen_Driver.H
    drivers/X11/N_X11_Window_Driver.H
    drivers/X11/n_x11_input.H
    drivers/Xlib/N_Xlib_Graphics_Driver.H
    drivers/Xlib/N_Font.H
    drivers/Xlib/N_Xlib_Copy_Surface_Driver.H
    drivers/Xlib/N_Xlib_Image_Surface_Driver.H
    drivers/Unix/N_Unix_System_Driver.H
 )
 if(NTK_USE_CAIRO)
   set(DRIVER_HEADER_FILES ${DRIVER_HEADER_FILES}
     drivers/Cairo/N_Cairo_Graphics_Driver.H
     drivers/Cairo/N_X11_Cairo_Graphics_Driver.H
   )
 elseif(USE_PANGO)
   set(DRIVER_HEADER_FILES ${DRIVER_HEADER_FILES}
     drivers/Cairo/N_Cairo_Graphics_Driver.H
   )
 endif(NTK_USE_CAIRO)

elseif(NTK_BACKEND_WAYLAND)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -I${CMAKE_CURRENT_BINARY_DIR}")
  set(DRIVER_FILES
    drivers/Posix/N_Posix_System_Driver.cxx
    drivers/Posix/N_Posix_Printer_Driver.cxx
    drivers/Unix/N_Unix_Screen_Driver.cxx
    drivers/Wayland/N_Wayland_Screen_Driver.cxx
    drivers/Wayland/N_Wayland_Window_Driver.cxx
    drivers/Unix/N_Unix_System_Driver.cxx
    drivers/Wayland/N_Wayland_Graphics_Driver.cxx
    drivers/Wayland/N_Wayland_Copy_Surface_Driver.cxx
    drivers/Wayland/N_Wayland_Image_Surface_Driver.cxx
    drivers/Wayland/n_wayland_clipboard_dnd.cxx
    drivers/Wayland/n_wayland_platform_init.cxx
    drivers/Cairo/N_Cairo_Graphics_Driver.cxx
    N_Native_File_Chooser_NTK.cxx
    N_Native_File_Chooser_GTK.cxx
  )

    list(APPEND DRIVER_FILES
      N_Native_File_Chooser_Kdialog.cxx
      N_Native_File_Chooser_Zenity.cxx
      N_Native_File_Chooser_Portal.cxx)

  if(NTK_USE_X11)
    list(APPEND DRIVER_FILES
      drivers/Cairo/N_X11_Cairo_Graphics_Driver.cxx
      drivers/X11/N_X11_Screen_Driver.cxx
      drivers/X11/N_X11_Window_Driver.cxx
      drivers/X11/n_x11_input.cxx
      drivers/Xlib/N_Xlib_Copy_Surface_Driver.cxx
      drivers/Xlib/N_Xlib_Image_Surface_Driver.cxx
      N_x.cxx
      n_dnd_x.cxx
      N_get_key.cxx
    )
  endif(NTK_USE_X11)

  set(DRIVER_HEADER_FILES
    drivers/Posix/N_Posix_System_Driver.H
    drivers/Wayland/N_Wayland_Screen_Driver.H
    drivers/Wayland/N_Wayland_Window_Driver.H
    drivers/Wayland/N_Wayland_Graphics_Driver.H
    drivers/Cairo/N_Cairo_Graphics_Driver.H
    drivers/Cairo/N_X11_Cairo_Graphics_Driver.H
    drivers/Wayland/N_Wayland_Copy_Surface_Driver.H
    drivers/Wayland/N_Wayland_Image_Surface_Driver.H
    drivers/Unix/N_Unix_System_Driver.H
  )

elseif(APPLE)

  # Apple Quartz

  set(DRIVER_FILES
    drivers/Quartz/N_Quartz_Graphics_Driver.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_color.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_rect.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_font.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_vertex.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_image.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_arci.cxx
    drivers/Quartz/N_Quartz_Graphics_Driver_line_style.cxx
    drivers/Quartz/N_Quartz_Copy_Surface_Driver.cxx
    drivers/Quartz/N_Quartz_Image_Surface_Driver.cxx
    drivers/Quartz/n_apple_keys.cxx
    drivers/Quartz/n_plex.cxx
    drivers/Cocoa/N_Cocoa_Window_Driver.cxx
    drivers/Cocoa/N_Cocoa_Screen_Driver.cxx
    drivers/Posix/N_Posix_System_Driver.cxx
    drivers/Darwin/N_Darwin_System_Driver.cxx
    N_get_key_mac.cxx
    drivers/Darwin/n_macOS_platform_init.cxx
  )
  set(DRIVER_HEADER_FILES
    drivers/Posix/N_Posix_System_Driver.H
    drivers/Darwin/N_Darwin_System_Driver.H
    drivers/Cocoa/N_Cocoa_Screen_Driver.H
    drivers/Cocoa/N_Cocoa_Window_Driver.H
    drivers/Cocoa/N_MacOS_Sys_Menu_Bar_Driver.H
    drivers/Quartz/N_Quartz_Graphics_Driver.H
    drivers/Quartz/N_Quartz_Copy_Surface_Driver.H
    drivers/Quartz/N_Font.H
    drivers/Quartz/N_Quartz_Image_Surface_Driver.H
  )

else()

  # Windows (Direct2D; GDI for printing)

  set(DRIVER_FILES
    drivers/WinAPI/N_WinAPI_System_Driver.cxx
    drivers/WinAPI/N_WinAPI_Screen_Driver.cxx
    drivers/WinAPI/N_WinAPI_Window_Driver.cxx
    drivers/WinAPI/n_win32_pointer.cxx
    drivers/WinAPI/N_WinAPI_Printer_Driver.cxx
    drivers/GDI/N_GDI_Graphics_Driver.cxx
    drivers/GDI/N_GDI_Graphics_Driver_arci.cxx
    drivers/GDI/N_GDI_Graphics_Driver_color.cxx
    drivers/GDI/N_GDI_Graphics_Driver_font.cxx
    drivers/GDI/N_GDI_Graphics_Driver_image.cxx
    drivers/GDI/N_GDI_Graphics_Driver_line_style.cxx
    drivers/GDI/N_GDI_Graphics_Driver_rect.cxx
    drivers/GDI/N_GDI_Graphics_Driver_vertex.cxx
    drivers/GDI/N_GDI_Copy_Surface_Driver.cxx
    drivers/GDI/N_GDI_Image_Surface_Driver.cxx
    drivers/Direct2D/N_D2D_Graphics_Driver.cxx
    N_win32.cxx
    n_dnd_win32.cxx
    N_Native_File_Chooser_WIN32.cxx
    N_get_key_win32.cxx
    drivers/WinAPI/n_WinAPI_platform_init.cxx
  )
  set(DRIVER_HEADER_FILES
    drivers/WinAPI/N_WinAPI_System_Driver.H
    drivers/WinAPI/N_WinAPI_Screen_Driver.H
    drivers/WinAPI/N_WinAPI_Window_Driver.H
    drivers/WinAPI/n_win32_pointer.h
    drivers/GDI/N_GDI_Graphics_Driver.H
    drivers/GDI/N_Font.H
    drivers/GDI/N_GDI_Copy_Surface_Driver.H
    drivers/GDI/N_GDI_Image_Surface_Driver.H
    drivers/Direct2D/N_D2D_Graphics_Driver.H
  )

endif()

source_group("Header Files" FILES ${HEADER_FILES})
source_group("Driver Source Files" FILES ${DRIVER_FILES})
source_group("Driver Header Files" FILES ${DRIVER_HEADER_FILES})

set(CPPFILES
  ${CPPFILES}
  ${DRIVER_FILES}
)

if(NTK_BUILD_FORMS)
  set(FORMS_FILES
    forms_compatibility.cxx
    forms_bitmap.cxx
    forms_free.cxx
    forms_fselect.cxx
    forms_pixmap.cxx
    forms_timer.cxx
  )
else()
  set(FORMS_FILES "")
endif()

set(GLCPPFILES
  N_Gl_Choice.cxx
  N_Gl_Device_Plugin.cxx
  N_Gl_Overlay.cxx
  N_Gl_Window.cxx
  freeglut_geometry.cxx
  freeglut_stroke_mono_roman.cxx
  freeglut_stroke_roman.cxx
  freeglut_teapot.cxx
  gl_draw.cxx
  gl_start.cxx
  glut_compatibility.cxx
  glut_font.cxx
)

set(GL_DRIVER_FILES)
if(NTK_BACKEND_WAYLAND)
  set(GL_DRIVER_FILES ${GL_DRIVER_FILES} drivers/Wayland/N_Wayland_Gl_Window_Driver.cxx)
  set(GL_DRIVER_HEADER_FILES drivers/Wayland/N_Wayland_Gl_Window_Driver.H)
  if(NTK_USE_X11)
    list(APPEND GL_DRIVER_FILES drivers/X11/N_X11_Gl_Window_Driver.cxx)
    list(APPEND GL_DRIVER_HEADER_FILES drivers/X11/N_X11_Gl_Window_Driver.H)
  endif(NTK_USE_X11)
elseif(NTK_USE_X11)
  set(GL_DRIVER_FILES ${GL_DRIVER_FILES} drivers/X11/N_X11_Gl_Window_Driver.cxx)
  set(GL_DRIVER_HEADER_FILES drivers/X11/N_X11_Gl_Window_Driver.H)
elseif(APPLE)
  set(GL_DRIVER_FILES ${GL_DRIVER_FILES} drivers/Cocoa/N_Cocoa_Gl_Window_Driver.mm)
  set(GL_DRIVER_HEADER_FILES drivers/Cocoa/N_Cocoa_Gl_Window_Driver.H)
elseif(WIN32)
  set(GL_DRIVER_FILES ${GL_DRIVER_FILES} drivers/WinAPI/N_WinAPI_Gl_Window_Driver.cxx)
  set(GL_DRIVER_HEADER_FILES drivers/WinAPI/N_WinAPI_Gl_Window_Driver.H)
endif(NTK_BACKEND_WAYLAND)


source_group("Driver Header Files" FILES ${GL_DRIVER_HEADER_FILES})
source_group("Driver Source Files" FILES ${GL_DRIVER_FILES})

set(GLCPPFILES
  ${GLCPPFILES}
  ${GL_DRIVER_FILES}
)
if(ANDROID)                                      # OpenGL ES: all of it is in there
  set(GLCPPFILES drivers/Android/N_Android_Gl_Window.cxx)
  set(GL_DRIVER_HEADER_FILES)
endif()

set(IMGCPPFILES
  n_images_core.cxx
  n_write_png.cxx
  N_BMP_Image.cxx
  N_File_Icon2.cxx
  N_GIF_Image.cxx
  N_Anim_GIF_Image.cxx
  N_Help_Dialog.cxx
  N_ICO_Image.cxx
  N_JPEG_Image.cxx
  N_PNG_Image.cxx
  N_PNM_Image.cxx
  N_Image_Reader.cxx
  N_SVG_Image.cxx
  N_Icon.cxx
  nanosvg.cxx
  drivers/SVG/N_SVG_File_Surface.cxx
)

set(CFILES
  flstring.c
  numericsort.c
  vsnprintf.c
  xutf8/is_right2left.c
  xutf8/is_spacing.c
  xutf8/case.c
)

if(NTK_USE_X11)
  list(APPEND CFILES
    xutf8/keysym2Ucs.c
    scandir_posix.c
  )
  if(NOT USE_XFT)
    list(APPEND CFILES
      xutf8/utf8Utils.c
      xutf8/utf8Wrap.c
      xutf8/utf8Input.c
    )
  endif(NOT USE_XFT)
endif(NTK_USE_X11)

if(NTK_BACKEND_WAYLAND)
  set(IDIRS "${CMAKE_CURRENT_BINARY_DIR}")
  set(CDEFS "_GNU_SOURCE;HAVE_MEMFD_CREATE;HAVE_MKOSTEMP;HAVE_POSIX_FALLOCATE")
  set(COPTS "-fPIC")
  if(NTK_USE_DBUS)
    pkg_check_modules(DBUS IMPORTED_TARGET dbus-1)
    if(DBUS_FOUND)
      set(CDEFS "${CDEFS};HAS_DBUS")
      set(IDIRS "${IDIRS};${DBUS_INCLUDE_DIRS}")
    endif(DBUS_FOUND)
  endif(NTK_USE_DBUS)
  if(USE_SYSTEM_LIBDECOR)
    set(CDEFS "${CDEFS};USE_SYSTEM_LIBDECOR;LIBDECOR_PLUGIN_DIR=${LIBDECOR_PLUGIN_DIR}")
    if(GTK_FOUND)
      set(CDEFS "${CDEFS};HAVE_GTK")
    endif(GTK_FOUND)
    set_source_files_properties(
      ${NTK_SOURCE_DIR}/third_party/libdecor/build/n_libdecor-plugins.c
      ${NTK_SOURCE_DIR}/third_party/libdecor/src/os-compatibility.c
      ${NTK_SOURCE_DIR}/third_party/libdecor/src/desktop-settings.c
      PROPERTIES COMPILE_DEFINITIONS "${CDEFS}"
      INCLUDE_DIRECTORIES "${IDIRS}"
      COMPILE_OPTIONS "${COPTS}"
      )
  else()
    set(IDIRS "${IDIRS};${NTK_SOURCE_DIR}/third_party/libdecor/src"
      "${NTK_SOURCE_DIR}/third_party/libdecor/src/plugins")
    set(CDEFS "${CDEFS};USE_SYSTEM_LIBDECOR=0;LIBDECOR_PLUGIN_API_VERSION=1"
      "LIBDECOR_PLUGIN_DIR=\"\"")
    if(GTK_FOUND AND NTK_USE_LIBDECOR_GTK)
      set(CDEFS "${CDEFS};HAVE_GTK")
    endif(GTK_FOUND AND NTK_USE_LIBDECOR_GTK)
    set_source_files_properties(
      ${NTK_SOURCE_DIR}/third_party/libdecor/build/n_libdecor.c
      ${NTK_SOURCE_DIR}/third_party/libdecor/build/n_libdecor-plugins.c
      ${NTK_SOURCE_DIR}/third_party/libdecor/src/os-compatibility.c
      ${NTK_SOURCE_DIR}/third_party/libdecor/src/desktop-settings.c
      PROPERTIES
      COMPILE_DEFINITIONS "${CDEFS}"
      INCLUDE_DIRECTORIES "${IDIRS}"
      COMPILE_OPTIONS "${COPTS}"
      )
  endif(USE_SYSTEM_LIBDECOR)
  set_source_files_properties(
    ${NTK_SOURCE_DIR}/src/drivers/Wayland/N_Wayland_Window_Driver.cxx
    ${NTK_SOURCE_DIR}/src/drivers/Wayland/N_Wayland_Screen_Driver.cxx
    PROPERTIES COMPILE_DEFINITIONS "USE_SYSTEM_LIBDECOR=${USE_SYSTEM_LIBDECOR}"
    )

  list(APPEND CFILES
    scandir_posix.c
    ../third_party/libdecor/src/desktop-settings.c
    ../third_party/libdecor/src/os-compatibility.c
    ../third_party/libdecor/build/n_libdecor-plugins.c
  )
  if(NTK_USE_X11)
    list(APPEND CFILES xutf8/keysym2Ucs.c)
  endif(NTK_USE_X11)
  if(NOT USE_SYSTEM_LIBDECOR)
    list(APPEND CFILES
      ../third_party/libdecor/build/n_libdecor.c
      ../third_party/libdecor/src/plugins/common/libdecor-cairo-blur.c
    )
  endif(NOT USE_SYSTEM_LIBDECOR)
endif(NTK_BACKEND_WAYLAND)

if(ANDROID)
  list(APPEND CFILES scandir_posix.c drivers/Android/n_android_main.c)
endif()

if(IOS)
  list(APPEND CFILES drivers/UIKit/n_uikit_main.c)
endif()

if(WIN32)
  list(APPEND CFILES
    scandir_win32.c
  )
endif(WIN32)

if(IOS)
  set(MMFILES
    drivers/UIKit/n_uikit_a11y.mm
    drivers/UIKit/n_uikit_app.mm
    drivers/UIKit/n_uikit_platform.mm
    n_notify_mac.mm
  )
  set_source_files_properties(drivers/UIKit/n_uikit_a11y.mm drivers/UIKit/n_uikit_app.mm drivers/UIKit/n_uikit_platform.mm
    PROPERTIES COMPILE_FLAGS -fobjc-arc)
elseif(APPLE AND NOT NTK_BACKEND_X11)
  set(MMFILES
    N_cocoa.mm
    drivers/Cocoa/N_Cocoa_Printer_Driver.mm
    N_Native_File_Chooser_MAC.mm
    N_MacOS_Sys_Menu_Bar.mm
    n_relief_mac.mm
    n_notify_mac.mm
    n_nsaccessibility.mm
  )
else()
  set(MMFILES)
endif()


#######################################################################

# prepare source files for shared and static NTK libraries

file(GLOB THEME_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/themes/*.theme.json)
set(THEMES_CXX ${CMAKE_CURRENT_BINARY_DIR}/n_themes_embedded.cxx)
add_custom_command(OUTPUT ${THEMES_CXX}
  COMMAND ${CMAKE_COMMAND} -DFROM=${PROJECT_SOURCE_DIR}/themes -DTO=${THEMES_CXX} -P ${PROJECT_SOURCE_DIR}/cmake/embed-themes.cmake
  DEPENDS ${THEME_FILES} ${PROJECT_SOURCE_DIR}/cmake/embed-themes.cmake
  COMMENT "Embedding the themes" VERBATIM)
set_property(SOURCE ${THEMES_CXX} APPEND PROPERTY INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR})
list(APPEND CPPFILES ${THEMES_CXX})

set(SHARED_FILES ${CPPFILES} ${MMFILES} ${CFILES} ${PSFILES})
list(APPEND SHARED_FILES ${HEADER_FILES} ${DRIVER_HEADER_FILES})

set(STATIC_FILES ${SHARED_FILES})

# Visual Studio (MSVC) is known to need WinMain() and maybe BORLAND
# needs it as well, hence we include it on all Windows platforms.
# The GNU compilers (MinGW, MSYS2, Cygwin) disable compilation inside
# the source file which is what we finally want and need.

if(WIN32)
  list(APPEND STATIC_FILES n_call_main.c)
endif()

#######################################################################
#
# Prepare optional libs for shared and static NTK libraries.
#
# Notes:
#  -  'OPTIONAL_LIBS' is a CMake 'list' but must not contain arbitrary
#     CMake targets because these targets would be propagated to
#     consumer projects. The macro below simplifies adding link
#     libraries of such targets to 'OPTIONAL_LIBS'.
#  -  'OPTIONAL_INCLUDES' is a similar CMake list that defines additional
#     include directories.
#
# This macro appends link libraries to 'OPTIONAL_LIBS' and include
# directories to 'OPTIONAL_INCLUDES'.
#
# Input:
# 'targets' may be a CMake list of targets or a single target.
#     It must be quoted if multiple targets are to be added in
#     one call (see examples below).
#
#######################################################################

set(OPTIONAL_LIBS)
set(OPTIONAL_INCLUDES)

macro(append_optional_libs targets)
  foreach(_target ${targets})
    get_target_property(_link_libraries ${_target} INTERFACE_LINK_LIBRARIES)
    if(_link_libraries)
      list(APPEND OPTIONAL_LIBS ${_link_libraries})
    endif()
    get_target_property(_include_dirs ${_target} INTERFACE_INCLUDE_DIRECTORIES)
    if(_include_dirs)
      list(APPEND OPTIONAL_INCLUDES ${_include_dirs})
    endif()
  endforeach()
  unset(_target)
  unset(_link_libraries)
  unset(_include_dirs)
endmacro()

# Add the required properties for ${OPTIONAL_LIBS} to the given target.
# Note: we must use 'PUBLIC', see GitHub Issue #1173

macro(add_optional_libs target)
  target_link_libraries     (${target} PUBLIC ${OPTIONAL_LIBS})
  target_include_directories(${target} PUBLIC ${OPTIONAL_INCLUDES})
endmacro()

# Build the list of optional libs

if(LIB_dl)
  list(APPEND OPTIONAL_LIBS ${LIB_dl})
endif(LIB_dl)

if(USE_THREADS)
  list(APPEND OPTIONAL_LIBS ${CMAKE_THREAD_LIBS_INIT})
endif(USE_THREADS)

if(NTK_USE_X11)
  list(APPEND OPTIONAL_LIBS ${X11_LIBRARIES})
  list(APPEND OPTIONAL_INCLUDES ${X11_INCLUDE_DIR})
endif(NTK_USE_X11)

if(ANDROID)
  list(APPEND OPTIONAL_LIBS log jnigraphics)
endif()

if(WIN32)
  list(APPEND OPTIONAL_LIBS comctl32 ws2_32 oleaut32 d2d1 dwrite d3d11 dxguid msimg32)
endif(WIN32)

if(HAVE_XINERAMA)
  list(APPEND OPTIONAL_LIBS ${X11_Xinerama_LIB})
endif(HAVE_XINERAMA)

if(HAVE_XFIXES)
  list(APPEND OPTIONAL_LIBS ${X11_Xfixes_LIB})
endif(HAVE_XFIXES)

if(HAVE_XCURSOR)
  list(APPEND OPTIONAL_LIBS ${X11_Xcursor_LIB})
endif(HAVE_XCURSOR)

if(HAVE_XINPUT)
  list(APPEND OPTIONAL_LIBS ${X11_Xi_LIB})
endif(HAVE_XINPUT)

if(HAVE_XRENDER)
  list(APPEND OPTIONAL_LIBS ${X11_Xrender_LIB})
endif(HAVE_XRENDER)

# Themes: the ones in themes/ are part of the library, others are found in folders
set_property(SOURCE n_theme_file.cxx APPEND PROPERTY COMPILE_DEFINITIONS
  "NTK_THEMES_INSTALLED=\"${CMAKE_INSTALL_FULL_DATADIR}/ntk/themes\"")

# ReliefUI scheme: where to find its fonts (IBM Plex), installed or in the source tree
set_source_files_properties(N_Relief.cxx PROPERTIES COMPILE_DEFINITIONS
  "NTK_RELIEF_FONTS_INSTALLED=\"${CMAKE_INSTALL_FULL_DATADIR}/ntk/fonts\";NTK_RELIEF_FONTS_SOURCE=\"${PROJECT_SOURCE_DIR}/third_party/fonts/ibm-plex\"")

# ReliefUI scheme: follow the desktop through the freedesktop portal (D-Bus)
if(NTK_USE_DBUS AND DBUS_FOUND)
  set_property(SOURCE n_relief_portal.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_RELIEF_PORTAL=1)
  set_property(SOURCE n_relief_portal.cxx APPEND PROPERTY INCLUDE_DIRECTORIES ${DBUS_INCLUDE_DIRS})
  # accessibility: AT-SPI2 for screen readers
  set_property(SOURCE n_atspi.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_A11Y_ATSPI=1)
  set_property(SOURCE n_atspi.cxx APPEND PROPERTY INCLUDE_DIRECTORIES ${DBUS_INCLUDE_DIRS})
  # file dialogs: the desktop's own, through the portal
  set_property(SOURCE N_Native_File_Chooser_Portal.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_FILE_CHOOSER_PORTAL=1)
  set_property(SOURCE N_Native_File_Chooser_Portal.cxx APPEND PROPERTY INCLUDE_DIRECTORIES ${DBUS_INCLUDE_DIRS})
  # desktop notifications
  set_property(SOURCE N_Notify.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_NOTIFY_DBUS=1)
  set_property(SOURCE N_Notify.cxx APPEND PROPERTY INCLUDE_DIRECTORIES ${DBUS_INCLUDE_DIRS})
  # the desktop's icon theme
  set_property(SOURCE n_icon_theme.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_ICON_THEME_DBUS=1)
  set_property(SOURCE n_icon_theme.cxx APPEND PROPERTY INCLUDE_DIRECTORIES ${DBUS_INCLUDE_DIRS})
endif()

if(USE_PANGO)
  # The ReliefUI scheme loads its font through fontconfig and Pango's fontconfig map
  pkg_check_modules(PANGOFT2 IMPORTED_TARGET pangoft2)
  if(PANGOFT2_FOUND AND LIB_fontconfig)
    set_property(SOURCE N_Relief.cxx APPEND PROPERTY COMPILE_DEFINITIONS NTK_RELIEF_FONTCONFIG=1)
    append_optional_libs(PkgConfig::PANGOFT2)
    list(APPEND OPTIONAL_LIBS ${LIB_fontconfig})
  endif()
  list(APPEND OPTIONAL_LIBS ${HAVE_LIB_PANGO})
  append_optional_libs(PkgConfig::PANGOCAIRO)
  list(APPEND OPTIONAL_LIBS ${HAVE_LIB_GOBJECT})
  if(USE_PANGOXFT)
    append_optional_libs(PkgConfig::PANGOXFT)
  endif(USE_PANGOXFT)
endif(USE_PANGO)

if(USE_XFT)
  list(APPEND OPTIONAL_LIBS ${X11_Xft_LIB})
  if(LIB_fontconfig)
    list(APPEND OPTIONAL_LIBS ${LIB_fontconfig})
  endif(LIB_fontconfig)
endif(USE_XFT)

if(UNIX AND NTK_BACKEND_WAYLAND)
  pkg_get_variable(PROTOCOLS wayland-protocols pkgdatadir)
  # replace "//" with "/"
  string(REPLACE "//" "/" PROTOCOLS ${PROTOCOLS})

  # The following variable is used for finding required files and to terminate
  # the build if one or more files are not found. For user convenience
  # the build is terminated after *all* files have been checked.
  set(STOP_REQUIRED FALSE)

  set(INFILE ${PROTOCOLS}/stable/xdg-shell/xdg-shell.xml)
  n_check_required_file(STOP_REQUIRED ${INFILE})
  add_custom_command(
    OUTPUT xdg-shell-protocol.c xdg-shell-client-protocol.h
    COMMAND wayland-scanner private-code  ${INFILE} xdg-shell-protocol.c
    COMMAND wayland-scanner client-header ${INFILE} xdg-shell-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  list(APPEND STATIC_FILES "xdg-shell-protocol.c")
  list(APPEND SHARED_FILES "xdg-shell-protocol.c")

  if(NOT USE_SYSTEM_LIBDECOR)
    set(INFILE ${PROTOCOLS}/unstable/xdg-decoration/xdg-decoration-unstable-v1.xml)
    n_check_required_file(STOP_REQUIRED ${INFILE})
    add_custom_command(
      OUTPUT xdg-decoration-protocol.c xdg-decoration-client-protocol.h
      COMMAND wayland-scanner private-code  ${INFILE} xdg-decoration-protocol.c
      COMMAND wayland-scanner client-header ${INFILE} xdg-decoration-client-protocol.h
      DEPENDS ${INFILE}
      VERBATIM
    )
    list(APPEND STATIC_FILES "xdg-decoration-protocol.c")
    list(APPEND SHARED_FILES "xdg-decoration-protocol.c")
  endif(NOT USE_SYSTEM_LIBDECOR)

  set(INFILE ${NTK_SOURCE_DIR}/third_party/libdecor/build/gtk-shell.xml)
  add_custom_command(
    OUTPUT gtk-shell-protocol.c gtk-shell-client-protocol.h
    COMMAND wayland-scanner private-code  ${INFILE} gtk-shell-protocol.c
    COMMAND wayland-scanner client-header ${INFILE} gtk-shell-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  list(APPEND STATIC_FILES "gtk-shell-protocol.c")
  list(APPEND SHARED_FILES "gtk-shell-protocol.c")

  set(WAYLAND_BLUR_USERS drivers/Wayland/N_Wayland_Window_Driver.cxx drivers/Wayland/N_Wayland_Screen_Driver.cxx)
  # blur behind windows: the common protocol, if wayland-protocols has it, and KWin's
  set(INFILE ${PROTOCOLS}/staging/ext-background-effect/ext-background-effect-v1.xml)
  if(EXISTS ${INFILE})
    set_property(SOURCE ${WAYLAND_BLUR_USERS} APPEND PROPERTY COMPILE_DEFINITIONS HAVE_EXT_BACKGROUND_EFFECT=1)
    add_custom_command(
      OUTPUT ext-background-effect-protocol.c ext-background-effect-client-protocol.h
      COMMAND wayland-scanner private-code  ${INFILE} ext-background-effect-protocol.c
      COMMAND wayland-scanner client-header ${INFILE} ext-background-effect-client-protocol.h
      DEPENDS ${INFILE}
      VERBATIM
    )
    list(APPEND STATIC_FILES "ext-background-effect-protocol.c")
    list(APPEND SHARED_FILES "ext-background-effect-protocol.c")
  endif()
  # scales such as 1.25, and the true size of screens that have one
  set(INFILE ${PROTOCOLS}/staging/fractional-scale/fractional-scale-v1.xml)
  if(EXISTS ${INFILE})
    set_property(SOURCE ${WAYLAND_BLUR_USERS} APPEND PROPERTY COMPILE_DEFINITIONS HAVE_FRACTIONAL_SCALE=1)
    foreach(protocol staging/fractional-scale/fractional-scale-v1 stable/viewporter/viewporter
                     unstable/xdg-output/xdg-output-unstable-v1)
      set(INFILE ${PROTOCOLS}/${protocol}.xml)
      get_filename_component(protocol ${protocol} NAME)
      add_custom_command(
        OUTPUT ${protocol}-protocol.c ${protocol}-client-protocol.h
        COMMAND wayland-scanner private-code  ${INFILE} ${protocol}-protocol.c
        COMMAND wayland-scanner client-header ${INFILE} ${protocol}-client-protocol.h
        DEPENDS ${INFILE}
        VERBATIM
      )
      list(APPEND STATIC_FILES "${protocol}-protocol.c")
      list(APPEND SHARED_FILES "${protocol}-protocol.c")
    endforeach()
  endif()
  # pens: the protocol was "unstable" in wayland-protocols before 1.35, and is the same
  foreach(INFILE ${PROTOCOLS}/stable/tablet/tablet-v2.xml ${PROTOCOLS}/unstable/tablet/tablet-unstable-v2.xml)
    if(EXISTS ${INFILE})
      set_property(SOURCE ${WAYLAND_BLUR_USERS} APPEND PROPERTY COMPILE_DEFINITIONS HAVE_TABLET=1)
      add_custom_command(
        OUTPUT tablet-v2-protocol.c tablet-v2-client-protocol.h
        COMMAND wayland-scanner private-code  ${INFILE} tablet-v2-protocol.c
        COMMAND wayland-scanner client-header ${INFILE} tablet-v2-client-protocol.h
        DEPENDS ${INFILE}
        VERBATIM
      )
      list(APPEND STATIC_FILES "tablet-v2-protocol.c")
      list(APPEND SHARED_FILES "tablet-v2-protocol.c")
      break()
    endif()
  endforeach()
  set(INFILE ${CMAKE_CURRENT_SOURCE_DIR}/drivers/Wayland/protocols/ntk-kde-blur.xml)
  add_custom_command(
    OUTPUT ntk-kde-blur-protocol.c ntk-kde-blur-client-protocol.h
    COMMAND wayland-scanner private-code  ${INFILE} ntk-kde-blur-protocol.c
    COMMAND wayland-scanner client-header ${INFILE} ntk-kde-blur-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  list(APPEND STATIC_FILES "ntk-kde-blur-protocol.c")
  list(APPEND SHARED_FILES "ntk-kde-blur-protocol.c")
  # panels, docks, launchers: N_Shell_Window. Not in wayland-protocols, so it's here
  set(INFILE ${CMAKE_CURRENT_SOURCE_DIR}/drivers/Wayland/protocols/wlr-layer-shell-unstable-v1.xml)
  add_custom_command(
    OUTPUT wlr-layer-shell-protocol.c wlr-layer-shell-client-protocol.h
    COMMAND wayland-scanner private-code  ${INFILE} wlr-layer-shell-protocol.c
    COMMAND wayland-scanner client-header ${INFILE} wlr-layer-shell-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  list(APPEND STATIC_FILES "wlr-layer-shell-protocol.c")
  list(APPEND SHARED_FILES "wlr-layer-shell-protocol.c")

  set(INFILE ${PROTOCOLS}/unstable/text-input/text-input-unstable-v3.xml)
  n_check_required_file(STOP_REQUIRED ${INFILE})
  add_custom_command(
    OUTPUT text-input-protocol.c text-input-client-protocol.h
    COMMAND wayland-scanner private-code  ${INFILE} text-input-protocol.c
    COMMAND wayland-scanner client-header ${INFILE} text-input-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  list(APPEND STATIC_FILES "text-input-protocol.c")
  list(APPEND SHARED_FILES "text-input-protocol.c")

  if(STOP_REQUIRED)
    message(FATAL_ERROR "*** Terminating: one or more required file(s) were not found. ***")
  endif()

  if(NTK_USE_GL)
    append_optional_libs("PkgConfig::WLD_EGL;PkgConfig::PKG_EGL")
  endif(NTK_USE_GL)

  if(USE_SYSTEM_LIBDECOR)
    append_optional_libs(PkgConfig::SYSTEM_LIBDECOR)
  elseif(GTK_FOUND AND NTK_USE_LIBDECOR_GTK)
    append_optional_libs(PkgConfig::GTK)
  endif()

  append_optional_libs("PkgConfig::WLDCURSOR;PkgConfig::WLDCLIENT;PkgConfig::XKBCOMMON")

  if(NTK_USE_DBUS AND DBUS_FOUND)
    append_optional_libs(PkgConfig::DBUS)
  endif()

endif(UNIX AND NTK_BACKEND_WAYLAND)

list(REMOVE_DUPLICATES OPTIONAL_LIBS)
list(REMOVE_DUPLICATES OPTIONAL_INCLUDES)

#######################################################################

n_add_library(ntk STATIC "${STATIC_FILES}")
add_optional_libs(ntk)
if(IOS)                                          # UIKit has the first thread: n_uikit_app.mm starts main()
  target_link_options(ntk INTERFACE "LINKER:-e,_n_ios_start")
endif()

#######################################################################

if(NTK_BUILD_FORMS)
  n_add_library(ntk_forms STATIC "${FORMS_FILES}")
  target_link_libraries(ntk_forms PUBLIC ntk::ntk)
endif()

#######################################################################

if(0)
  message(STATUS "----------------------   ntk_images   -----------------------")
  n_debug_var(NTK_JPEG_LIBRARIES)
  n_debug_var(NTK_PNG_LIBRARIES)
  n_debug_var(NTK_ZLIB_LIBRARIES)
  n_debug_var(NTK_IMAGE_LIBRARIES)
  message(STATUS "----------------------   ntk_images   -----------------------")
endif()

n_add_library(ntk_images STATIC "${IMGCPPFILES}")
target_link_libraries(ntk_images PUBLIC  ntk::ntk)
target_link_libraries(ntk_images PRIVATE ${NTK_IMAGE_LIBRARIES})

if(NTK_USE_BUNDLED_JPEG)
  target_include_directories(ntk_images PUBLIC
    $<BUILD_INTERFACE:${NTK_SOURCE_DIR}/third_party/jpeg>
    $<INSTALL_INTERFACE:include/NTK/images>)
endif()

if(NTK_USE_BUNDLED_PNG)
  target_include_directories(ntk_images PUBLIC
    $<BUILD_INTERFACE:${NTK_SOURCE_DIR}/third_party/png>
    $<INSTALL_INTERFACE:include/NTK/images>)
endif()

if(NTK_USE_BUNDLED_ZLIB)
  target_include_directories(ntk_images PUBLIC
    $<BUILD_INTERFACE:${NTK_SOURCE_DIR}/third_party/zlib>
    $<INSTALL_INTERFACE:include/NTK/images>)
endif()

#######################################################################

if(NTK_USE_GL)
  n_add_library(ntk_gl STATIC "${GLCPPFILES};${GL_HEADER_FILES};${GL_DRIVER_HEADER_FILES}")
  target_link_libraries(ntk_gl PUBLIC ${OPENGL_LIBRARIES} ntk::ntk)
  target_include_directories(ntk_gl PUBLIC ${OPENGL_INCLUDE_DIR} ${OPENGL_INCLUDE_DIRS})

  # Add "optional libs" (FIXME: this can be optimized, we don't need *all* these libs here)
  add_optional_libs(ntk_gl)

  if(NTK_OPENGL_GLU_INCLUDE_DIR)
    target_include_directories(ntk_gl PUBLIC ${NTK_OPENGL_GLU_INCLUDE_DIR})
  endif()
endif(NTK_USE_GL)

if(NTK_USE_VULKAN)
  n_add_library(ntk_vulkan STATIC "N_Vulkan_Window.cxx")
  target_link_libraries(ntk_vulkan PUBLIC ntk::ntk PRIVATE ${CMAKE_DL_LIBS})
  target_include_directories(ntk_vulkan PRIVATE ${NTK_VULKAN_INCLUDE_DIR})
  add_optional_libs(ntk_vulkan)
endif()

if(NTK_USE_METAL)
  set_source_files_properties(drivers/Metal/N_Metal_Window.mm PROPERTIES COMPILE_FLAGS -fobjc-arc)
  n_add_library(ntk_metal STATIC "drivers/Metal/N_Metal_Window.mm")
  target_link_libraries(ntk_metal PUBLIC ntk::ntk "-framework Metal" "-framework QuartzCore")
endif()

#######################################################################
# Build shared libraries (optional)
#######################################################################
# Shared libraries, part 1: everything except Visual Studio (MSVC)
#######################################################################

if(NTK_BUILD_SHARED_LIBS AND NOT MSVC)

  n_add_library(ntk SHARED "${SHARED_FILES}")
  add_optional_libs(ntk-shared)

  ###################################################################

  if(NTK_BUILD_FORMS)
    n_add_library(ntk_forms SHARED "${FORMS_FILES}")
    target_link_libraries(ntk_forms-shared PUBLIC ntk::ntk-shared)
  endif()

  ###################################################################

  n_add_library(ntk_images SHARED "${IMGCPPFILES}")
  target_link_libraries(ntk_images-shared PUBLIC ntk::ntk-shared)

  target_link_libraries(ntk_images PUBLIC ${NTK_JPEG_LIBRARIES})
  target_link_libraries(ntk_images PUBLIC ${NTK_PNG_LIBRARIES})
  target_link_libraries(ntk_images PUBLIC ${NTK_IMAGE_LIBRARIES})

  if(NTK_USE_BUNDLED_JPEG)
    target_include_directories(ntk_images-shared PUBLIC
      $<BUILD_INTERFACE:${NTK_SOURCE_DIR}/third_party/jpeg>
      # $<INSTALL_INTERFACE:include>
    )
  endif()

  if(NTK_USE_BUNDLED_JPEG)
    target_link_libraries(ntk_images-shared PUBLIC ntk::jpeg-shared)
  else()
    target_link_libraries(ntk_images-shared PUBLIC ${JPEG_LIBRARIES})
  endif()

  if(NTK_USE_BUNDLED_PNG)
    target_link_libraries(ntk_images-shared PUBLIC ntk::png-shared)
  else()
    target_link_libraries(ntk_images-shared PUBLIC ${PNG_LIBRARIES})
  endif()

  ###################################################################

  if(NTK_USE_GL)
    n_add_library(ntk_gl SHARED "${GLCPPFILES};${GL_HEADER_FILES};${GL_DRIVER_HEADER_FILES}")
    target_link_libraries(ntk_gl-shared PUBLIC ${OPENGL_LIBRARIES} ntk::ntk-shared)
    target_include_directories(ntk_gl-shared PUBLIC ${OPENGL_INCLUDE_DIR} ${OPENGL_INCLUDE_DIRS})

    # Add "optional libs" (FIXME: this can be optimized, we don't need *all* these libs here)
    add_optional_libs(ntk_gl-shared)

    if(NTK_OPENGL_GLU_INCLUDE_DIR)
      target_include_directories(ntk_gl-shared PUBLIC ${NTK_OPENGL_GLU_INCLUDE_DIR})
    endif()
  endif(NTK_USE_GL)

  if(NTK_USE_METAL)
    n_add_library(ntk_metal SHARED "drivers/Metal/N_Metal_Window.mm")
    target_link_libraries(ntk_metal-shared PUBLIC ntk::ntk-shared "-framework Metal" "-framework QuartzCore")
  endif()
  if(NTK_USE_VULKAN)
    n_add_library(ntk_vulkan SHARED "N_Vulkan_Window.cxx")
    target_link_libraries(ntk_vulkan-shared PUBLIC ntk::ntk-shared PRIVATE ${CMAKE_DL_LIBS})
    target_include_directories(ntk_vulkan-shared PRIVATE ${NTK_VULKAN_INCLUDE_DIR})
    add_optional_libs(ntk_vulkan-shared)
  endif()

endif(NTK_BUILD_SHARED_LIBS AND NOT MSVC)

#######################################################################
# Shared libraries, part 2: Visual Studio (MSVC)
#######################################################################

# Note to devs: As of June 2020 we can't build separate shared libs
# (DLL's) under Windows with Visual Studio (MSVC) but we can build one
# big DLL that comprises all NTK and optional PNG, JPEG, and ZLIB libs.
# The reason is the common DLL linkage (NTK_EXPORT) for all libs. This
# might be changed in the future but it would require a lot of work.
# AlbrechtS

if(NTK_BUILD_SHARED_LIBS AND MSVC)

  set(SOURCES ${SHARED_FILES} ${FORMS_FILES} ${IMGCPPFILES})
  if(NTK_USE_VULKAN)
    list(APPEND SOURCES N_Vulkan_Window.cxx)
  endif()
  if(OPENGL_FOUND)
    list(APPEND SOURCES ${GLCPPFILES} ${GL_HEADER_FILES} ${GL_DRIVER_HEADER_FILES})
  endif(OPENGL_FOUND)

  n_add_library(ntk SHARED "${SOURCES}")
  add_optional_libs(ntk-shared)
  if(NTK_USE_VULKAN)
    target_include_directories(ntk-shared PRIVATE ${NTK_VULKAN_INCLUDE_DIR})
  endif()

  if(NTK_USE_BUNDLED_JPEG)
    target_link_libraries(ntk-shared PUBLIC ntk::jpeg-shared)
  else()
    target_link_libraries(ntk-shared PUBLIC ${NTK_JPEG_LIBRARIES})
  endif()

  if(NTK_USE_BUNDLED_PNG)
    target_link_libraries(ntk-shared PUBLIC ntk::png-shared)
  else()
    target_link_libraries(ntk-shared PUBLIC ${NTK_PNG_LIBRARIES})
  endif()

  if(OPENGL_FOUND)
    target_link_libraries(ntk-shared PUBLIC ${OPENGL_LIBRARIES})
    target_include_directories(ntk-shared PUBLIC ${OPENGL_INCLUDE_DIR} ${OPENGL_INCLUDE_DIRS})
    if(NTK_OPENGL_GLU_INCLUDE_DIR)
      target_include_directories(ntk-shared PUBLIC ${NTK_OPENGL_GLU_INCLUDE_DIR})
    endif()
  endif(OPENGL_FOUND)

endif(NTK_BUILD_SHARED_LIBS AND MSVC)

#######################################################################

set(NTK_LIBRARIES ${NTK_LIBRARIES} PARENT_SCOPE)
set(NTK_LIBRARIES_SHARED ${NTK_LIBRARIES_SHARED} PARENT_SCOPE)
