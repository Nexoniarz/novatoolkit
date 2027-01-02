#
# NTK's automated tests: one program, ntk-tests. ctest runs it on every desktop
# this computer can start without a screen (desktop.sh):
#
#   ctest --preset default                              all of them, side by side
#   ctest --preset default -R sway                      on one
#   NTK_TESTS="view task" ctest --preset default        only tests with these words in their names
#
# Copyright 2026-2027 by the NovaToolkit authors.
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
  test_controls.cxx
  test_data_view.cxx
  test_dock.cxx
  test_export.cxx
  test_file_chooser.cxx
  test_glass.cxx
  test_header_bar.cxx
  test_keyboard.cxx
  test_language.cxx
  test_layout.cxx
  test_lists.cxx
  test_model.cxx
  test_pictures.cxx
  test_relief.cxx
  test_rich.cxx
  test_signal.cxx
  test_task.cxx
  test_theme.cxx
  test_touch.cxx
  test_action.cxx
  test_android.cxx
  test_uia.cxx
  test_undo.cxx
  test_shell.cxx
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
target_link_libraries(ntk-tests PRIVATE ntk::ntk ntk::images)
if(WIN32)
  target_link_libraries(ntk-tests PRIVATE imm32)  # what an input method was told
endif()
file(GLOB PICTURES CONFIGURE_DEPENDS relief/*.png)
add_custom_command(                               # ReliefUI's CSS, photographed (cmake/relief-pictures.cmake)
  OUTPUT relief_pictures.h
  COMMAND ${CMAKE_COMMAND} -DOUT=${CMAKE_CURRENT_BINARY_DIR}/relief_pictures.h -P ${CMAKE_CURRENT_SOURCE_DIR}/relief/pictures.cmake
  DEPENDS ${PICTURES} relief/pictures.cmake
  VERBATIM
)
target_sources(ntk-tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/relief_pictures.h)
target_include_directories(ntk-tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/themes)     # for the ones that the tests write
target_compile_definitions(ntk-tests PRIVATE NTK_THEMES_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/../themes"
  NTK_TEST_FOLDER="${CMAKE_CURRENT_BINARY_DIR}/themes")
if(NTK_USE_GL)
  target_sources(ntk-tests PRIVATE test_gl.cxx)
  target_link_libraries(ntk-tests PRIVATE ntk::gl)
endif()
if(NTK_USE_METAL)
  target_sources(ntk-tests PRIVATE test_metal.mm)
  set_source_files_properties(test_metal.mm PROPERTIES COMPILE_FLAGS -fobjc-arc)
  target_link_libraries(ntk-tests PRIVATE ntk::metal)
endif()
if(NTK_USE_VULKAN)
  target_sources(ntk-tests PRIVATE test_vulkan.cxx)
  target_link_libraries(ntk-tests PRIVATE ntk::vulkan)
  target_include_directories(ntk-tests PRIVATE ${NTK_VULKAN_INCLUDE_DIR})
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

# ------------------------------------------------------------------ where ctest runs it

set(NTK_TEST_ENVIRONMENT NTK_RELIEF_FOLLOW_SYSTEM=0 NTK_A11Y=0 NTK_REDUCED_MOTION=1)       # not this desktop's settings
if(APPLE)
  list(REMOVE_ITEM NTK_TEST_ENVIRONMENT NTK_A11Y=0)          # mac_voiceover needs it, and nothing listens
endif()
function(ntk_test_on NAME)
  add_test(NAME ${NAME} COMMAND ${ARGN})
  set_tests_properties(${NAME} PROPERTIES ENVIRONMENT "${NTK_TEST_ENVIRONMENT}" TIMEOUT 900)
endfunction()

if(ANDROID)
  include(../cmake/ntk-android.cmake)
  ntk_android_app(ntk-tests ID org.novatoolkit.ntk_tests ALL)
  ntk_android_sdk(NTK_ANDROID_SDK)
  ntk_test_on(android sh ${CMAKE_CURRENT_SOURCE_DIR}/android.sh ${NTK_ANDROID_SDK} ${CMAKE_BINARY_DIR}/device ${CMAKE_BINARY_DIR}/ntk-tests.apk)
elseif(IOS)
  ntk_test_on(ios bash ${CMAKE_CURRENT_SOURCE_DIR}/ios.sh ${CMAKE_BINARY_DIR})
elseif(WIN32 AND CMAKE_CROSSCOMPILING)
  ntk_test_on(wine sh ${CMAKE_CURRENT_SOURCE_DIR}/desktop.sh wine $<TARGET_FILE:ntk-tests>)
elseif(WIN32 OR (APPLE AND NOT NTK_BACKEND_X11))
  ntk_test_on(ntk-tests ntk-tests)
else()
  # two Wayland desktops: they send the same events in a different order
  set(places)
  if(NTK_USE_X11)
    list(APPEND places x11 Xvfb)
  endif()
  if(NTK_USE_WAYLAND)
    list(APPEND places weston weston sway sway scaled sway)
  endif()
  while(places)
    list(POP_FRONT places place program)
    find_program(NTK_TEST_${program} ${program})
    mark_as_advanced(NTK_TEST_${program})
    if(NTK_TEST_${program})
      ntk_test_on(${place} sh ${CMAKE_CURRENT_SOURCE_DIR}/desktop.sh ${place} $<TARGET_FILE:ntk-tests>)
    else()
      message(STATUS "The tests won't run on ${place}: ${program} is missing")
    endif()
  endwhile()
endif()
if(TARGET nuid AND NOT CMAKE_CROSSCOMPILING)      # designs stay as they are when saved
  add_test(NAME nuid COMMAND ${CMAKE_COMMAND} -DNUID=$<TARGET_FILE:nuid> -DSOURCE=${PROJECT_SOURCE_DIR}
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/nuid -P ${CMAKE_CURRENT_SOURCE_DIR}/nuid.cmake)
endif()
add_test(NAME names COMMAND ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/names.cmake)
if(TARGET ntk-port)                              # the tool that changes FLTK's names
  add_test(NAME port COMMAND ${CMAKE_COMMAND} -DPORT=$<TARGET_FILE:ntk-port> -DIN=${CMAKE_CURRENT_SOURCE_DIR}/port
    -DOUT=${CMAKE_CURRENT_BINARY_DIR}/port -P ${CMAKE_CURRENT_SOURCE_DIR}/port/port.cmake)
endif()
