#
# Photographs ReliefUI's own CSS, for NTK's tests to compare with.
#
#   cmake -DFROM=../ReliefUI -P cmake/relief-pictures.cmake
#
# The same few parts in every theme and density, as Chrome draws them, go into
# tests/relief/. tests/test_relief.cxx draws them with NTK. Run it after
# relief-sync.cmake. Needs Chrome or Chromium (-DCHROME=... if it isn't found).
#
# Copyright 2026-2027 by the NovaToolkit authors.
#

if(NOT FROM OR NOT EXISTS "${FROM}/dist/css/reliefui.css")
  message(FATAL_ERROR "Say where ReliefUI is (built): cmake -DFROM=../ReliefUI -P cmake/relief-pictures.cmake")
endif()
find_program(CHROME NAMES google-chrome chromium chromium-browser google-chrome-stable REQUIRED)
get_filename_component(CSS "${FROM}/dist/css/reliefui.css" ABSOLUTE)
get_filename_component(OUT "${CMAKE_CURRENT_LIST_DIR}/../tests/relief" ABSOLUTE)
set(PAGE "${OUT}/page.html")

# Places and sizes: also in tests/test_relief.cxx
set(PARTS [=[
<button class="rf-key" style="left:10px;top:10px"></button>
<button class="rf-key rf-key--primary" style="left:120px;top:10px"></button>
<button class="rf-key rf-key--danger" style="left:230px;top:10px"></button>
<button class="rf-key is-down" style="left:340px;top:10px"></button>
<input class="rf-input" style="left:10px;top:64px;width:150px">
<div class="rf-plane" style="left:170px;top:64px;width:120px;height:50px"></div>
<div class="rf-plane rf-plane--float" style="left:330px;top:70px;width:100px;height:40px"></div>
<input type="checkbox" class="rf-check" style="left:10px;top:140px">
<input type="checkbox" class="rf-check" style="left:40px;top:140px" checked>
<input type="radio" class="rf-radio" style="left:70px;top:140px">
<input type="radio" class="rf-radio" style="left:100px;top:140px" checked>
<input type="checkbox" class="rf-switch" style="left:140px;top:136px">
<input type="checkbox" class="rf-switch" style="left:210px;top:136px" checked>
<input type="range" class="rf-slider" style="left:10px;top:184px;width:200px;--v:60%" value="60">
<div class="rf-well rf-progress" style="left:230px;top:180px;width:200px"><div class="rf-progress__bar" style="width:60%"></div></div>
<div class="rf-well rf-progress rf-progress--thin" style="left:230px;top:206px;width:200px"><div class="rf-progress__bar" style="width:60%"></div></div>
]=])

foreach(LOOK oled-comfortable-mono oled-compact-mono dark-comfortable-mono dark-compact-mono light-comfortable-mono
             light-compact-mono oled-comfortable-signal light-comfortable-green)
  string(REPLACE "-" ";" L ${LOOK})
  list(GET L 0 THEME)
  list(GET L 1 DENSITY)
  list(GET L 2 ACCENT)
  file(WRITE "${PAGE}" "<!doctype html><html data-theme=\"${THEME}\" data-density=\"${DENSITY}\" data-accent=\"${ACCENT}\">
<link rel=\"stylesheet\" href=\"file://${CSS}\">
<style>body>*{position:absolute!important;transition:none!important} button{width:100px} html{overflow:hidden}</style>
<body class=\"rf-app\">${PARTS}</body></html>")
  execute_process(
    COMMAND "${CHROME}" --headless=new --no-sandbox --disable-gpu --hide-scrollbars --force-color-profile=srgb
            --force-device-scale-factor=1 --window-size=460,430 "--screenshot=${OUT}/${LOOK}.png" "file://${PAGE}"
    OUTPUT_QUIET ERROR_QUIET COMMAND_ERROR_IS_FATAL ANY)
  message(STATUS "tests/relief/${LOOK}.png")
endforeach()
file(REMOVE "${PAGE}")
