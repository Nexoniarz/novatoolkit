#!/bin/sh
# Runs a program on a desktop without a screen, for ctest (see CMakeLists.txt here):
#
#   tests/desktop.sh x11|weston|sway|scaled|wine PROGRAM [ARGUMENT...]
#
# "scaled" is sway at 1.25. "wine" runs a program for Windows, in a Wine folder of its own.
# Needs Xvfb, weston, sway or wine. Works on Linux and BSD.
where=$1; shift
dir=$(mktemp -d "${TMPDIR:-/tmp}/ntk-test.XXXXXX") || exit 1
server=
finish() {
  [ "$where" = wine ] && wineserver -k 2>/dev/null    # this folder's only
  [ -n "$server" ] && kill "$server" 2>/dev/null && wait "$server" 2>/dev/null
  rm -rf "$dir"
}
trap finish EXIT
trap 'exit 130' INT TERM HUP
chmod 700 "$dir"

appears() {                                      # waits for a file, 15 seconds
  i=0
  while [ ! -S "$1" ] && [ ! -s "$1" ]; do
    i=$((i + 1))
    if [ $i -gt 300 ] || ! kill -0 "$server" 2>/dev/null; then
      echo "$where: the desktop didn't start"; cat "$dir/log"; exit 1
    fi
    sleep 0.05
  done
}
start_x11() {
  Xvfb -displayfd 3 -screen 0 1280x900x24 -nolisten tcp 3>"$dir/display" >"$dir/log" 2>&1 &
  server=$!
  appears "$dir/display"
  DISPLAY=:$(cat "$dir/display"); export DISPLAY
  unset WAYLAND_DISPLAY XAUTHORITY
}
start_sway() {
  # Windows keep their sizes. No Xwayland: its display may be the one the X11 tests just chose.
  { echo 'for_window [title=".*"] floating enable'; echo 'xwayland disable'; echo "$1"; } > "$dir/conf"
  WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 sway -c "$dir/conf" >"$dir/log" 2>&1 &
  server=$!
  appears "$dir/wayland-1"
  WAYLAND_DISPLAY=wayland-1; export WAYLAND_DISPLAY
}

case $where in
  x11) NTK_BACKEND=x11; export NTK_BACKEND; start_x11 ;;
  wine)
    start_x11
    WINEPREFIX=$dir/wine WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
    export WINEPREFIX WINEDEBUG WINEDLLOVERRIDES
    set -- wine "$@" ;;
  weston|sway|scaled)                            # their own folder: no clash with the real desktop
    XDG_RUNTIME_DIR=$dir NTK_BACKEND=wayland; export XDG_RUNTIME_DIR NTK_BACKEND
    unset DISPLAY WAYLAND_DISPLAY SWAYSOCK
    case $where in
      weston)
        weston --backend=headless --renderer=pixman --socket=ntk-test --width=1280 --height=900 --idle-time=0 >"$dir/log" 2>&1 &
        server=$!
        appears "$dir/ntk-test"
        WAYLAND_DISPLAY=ntk-test; export WAYLAND_DISPLAY ;;
      sway) start_sway "" ;;
      scaled)
        NTK_TEST_SCALE=1.25; export NTK_TEST_SCALE   # test_wayland.cxx looks if NTK has noticed
        start_sway "output * resolution 1600x1125 scale 1.25" ;;
    esac ;;
  *) echo "usage: $0 x11|weston|sway|scaled|wine PROGRAM"; exit 2 ;;
esac
"$@"
