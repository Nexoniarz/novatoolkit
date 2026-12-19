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
  test_controls.cxx
  test_layout.cxx
  test_model.cxx
  test_rich.cxx
  test_signal.cxx
  test_task.cxx
  test_theme.cxx
  test_touch.cxx
  test_action.cxx
  test_android.cxx
  test_uia.cxx
  test_undo.cxx
  test_wayland.cxx
  test_widgets.cxx
  test_windows.cxx
)
if(IOS)
  target_sources(ntk-tests PRIVATE test_ios.mm)
  set_source_files_properties(test_ios.mm PROPERTIES COMPILE_FLAGS -fobjc-arc)
  include(../cmake/ntk-ios.cmake)
  ntk_ios_app(ntk-tests)
elseif(APPLE AND NOT NTK_BACKEND_X11)
  target_sources(ntk-tests PRIVATE test_mac.mm)
endif()
target_link_libraries(ntk-tests PRIVATE ntk::ntk)
if(ANDROID AND NTK_USE_GL)
  target_sources(ntk-tests PRIVATE test_gl.cxx)
  target_link_libraries(ntk-tests PRIVATE ntk::gl)
endif()
find_program(WAYLAND_SCANNER wayland-scanner)
if(NTK_USE_WAYLAND AND WAYLAND_SCANNER)           # the tests play an input method, such as IBus
  enable_language(C)
  set(INFILE ${CMAKE_CURRENT_SOURCE_DIR}/protocols/input-method-unstable-v2.xml)
  add_custom_command(
    OUTPUT input-method-protocol.c input-method-client-protocol.h
    COMMAND ${WAYLAND_SCANNER} private-code ${INFILE} input-method-protocol.c
    COMMAND ${WAYLAND_SCANNER} client-header ${INFILE} input-method-client-protocol.h
    DEPENDS ${INFILE}
    VERBATIM
  )
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(WLD_TEST REQUIRED IMPORTED_TARGET wayland-client)
  target_sources(ntk-tests PRIVATE test_input_method.cxx input-method-protocol.c)
  target_include_directories(ntk-tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
  target_link_libraries(ntk-tests PRIVATE PkgConfig::WLD_TEST)
endif()
set_target_properties(ntk-tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_test(NAME ntk-tests COMMAND ntk-tests)
set_tests_properties(ntk-tests PROPERTIES
  ENVIRONMENT "NTK_ICYUS_FOLLOW_SYSTEM=0;NTK_A11Y=0;NTK_REDUCED_MOTION=1")
