#!/bin/bash
# Runs NTK's tests in an iPhone simulator, and photographs an example there. For ctest;
# by hand, on a Mac with Xcode: tests/ios.sh BUILD [EXAMPLE]
build=$1 example=${2:-app-library}
mkdir -p photographs
phone=$(xcrun simctl list devices available | grep -E '^ +iPhone' | tail -1 | grep -oE '[0-9A-F]{8}-[0-9A-F-]{27}')
[ -n "$phone" ] || { echo "no iPhone simulator"; exit 1; }
xcrun simctl boot "$phone"
xcrun simctl bootstatus "$phone" -b >/dev/null

tests=$(find "$build" -name ntk-tests.app -type d | head -1)
[ -d "$tests" ] || { echo "ntk-tests.app was not built"; exit 1; }
xcrun simctl install "$phone" "$tests" || exit 1
export SIMCTL_CHILD_NTK_REDUCED_MOTION=1 SIMCTL_CHILD_NTK_RELIEF_FOLLOW_SYSTEM=0
xcrun simctl launch --console-pty "$phone" org.novatoolkit.ntk-tests > tests.log 2>&1 &
job=$!
for i in $(seq 600); do                          # a hang must not eat the Mac's minutes
  grep -q "tests, .* failed" tests.log && break
  kill -0 $job 2>/dev/null || break
  sleep 1
done
kill $job 2>/dev/null
cat tests.log
if ! grep -q "tests, .* failed" tests.log; then
  xcrun simctl io "$phone" screenshot photographs/stuck.png
  sleep 5
  for f in ~/Library/Logs/DiagnosticReports/ntk-tests*; do [ -f "$f" ] && head -c 12000 "$f"; done
fi

unset SIMCTL_CHILD_NTK_REDUCED_MOTION SIMCTL_CHILD_NTK_RELIEF_FOLLOW_SYSTEM
app=$(find "$build" -name "$example.app" -type d | head -1)
if [ -d "$app" ]; then
  xcrun simctl install "$phone" "$app"
  xcrun simctl launch "$phone" "org.novatoolkit.$example"
  sleep 6
  xcrun simctl io "$phone" screenshot photographs/light.png
  xcrun simctl ui "$phone" appearance dark
  sleep 4
  xcrun simctl io "$phone" screenshot photographs/dark.png
fi
grep -q " tests, 0 failed" tests.log
