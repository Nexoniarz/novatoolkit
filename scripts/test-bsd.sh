#!/bin/sh
# Runs the tests on BSD, without a screen: scripts/test-bsd.sh build/bin/ntk-tests [name...]
# (On Linux: ./ntk test.) Needs Xvfb, xauth and sway.
exe=$1; shift
export NTK_RELIEF_FOLLOW_SYSTEM=0 NTK_A11Y=0 NTK_REDUCED_MOTION=1 LANG=C.UTF-8
bad=0

echo "testing on X11"
Xvfb :77 -screen 0 1280x900x24 >/dev/null 2>&1 &
server=$!
sleep 3
DISPLAY=:77 NTK_BACKEND=x11 "$exe" "$@" || bad=1
kill $server

echo "testing on Wayland (sway)"
XDG_RUNTIME_DIR=$(mktemp -d /tmp/ntk-test.XXXXXX)
export XDG_RUNTIME_DIR
chmod 700 "$XDG_RUNTIME_DIR"
echo 'for_window [title=".*"] floating enable' > "$XDG_RUNTIME_DIR/conf"
WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 \
  sway -c "$XDG_RUNTIME_DIR/conf" >/dev/null 2>&1 &
server=$!
sleep 4
WAYLAND_DISPLAY=wayland-1 NTK_BACKEND=wayland "$exe" "$@" || bad=1
kill $server
wait 2>/dev/null
rm -rf "$XDG_RUNTIME_DIR"
for c in *.core; do                              # where it crashed
  [ -f "$c" ] && lldb -b -o 'bt 40' -c "$c" "$exe" 2>&1 | tail -60
done
exit $bad
