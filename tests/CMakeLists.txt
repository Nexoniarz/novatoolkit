#
# NTK's automated tests: one program, ntk-tests. It needs a display;
# `./ntk test` gives it one without a screen, on X11 and on Wayland.
#
# Copyright 2026 by the NovaToolkit authors.
#

if(ANDROID)
  add_library(ntk-tests SHARED)
else()
  add_executable(ntk-tests)
endif()
target_sources(ntk-tests PRIVATE
  main.cxx
  test_accessible.cxx
  test_bidi.cxx
  test_calendar.cxx
  test_data_view.cxx
  test_export.cxx
  test_file_chooser.cxx
  test_glass.cxx
  test_header_bar.cxx
  test_keyboard.cxx
  test_language.cxx
  test_model.cxx
  test_rich.cxx
  test_signal.cxx
  test_task.cxx
  test_touch.cxx
  test_action.cxx
  test_android.cxx
  test_uia.cxx
  test_undo.cxx
  test_wayland.cxx
  test_widgets.cxx
  test_windows.cxx
)
if(APPLE AND NOT NTK_BACKEND_X11)
  target_sources(ntk-tests PRIVATE test_mac.mm)
endif()
target_link_libraries(ntk-tests PRIVATE ntk::ntk)
set_target_properties(ntk-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_test(NAME ntk-tests COMMAND ntk-tests)
set_tests_properties(ntk-tests PROPERTIES
  ENVIRONMENT "NTK_ICYUS_FOLLOW_SYSTEM=0;NTK_A11Y=0;NTK_REDUCED_MOTION=1")
