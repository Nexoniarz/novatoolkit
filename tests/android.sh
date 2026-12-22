#!/bin/sh
# Runs NTK's tests on the phone that is plugged in, or in an emulator of its own:
#
#   tests/android.sh SDK FOLDER ntk-tests.apk [WORD...]
#
# ANDROID_SERIAL chooses a phone when there are several. FOLDER keeps the emulator's files.
sdk=$1 folder=$2 apk=$3; shift 3
words=${*:-$NTK_TESTS}
adb=$sdk/platform-tools/adb
app=org.novatoolkit.ntk_tests
emulator=
log=$folder/tests.log
finish() {
  [ -n "$reader" ] && kill "$reader" 2>/dev/null
  if [ -n "$emulator" ]; then "$adb" emu kill >/dev/null 2>&1; sleep 3; kill "$emulator" 2>/dev/null; fi
}
trap finish EXIT
trap 'exit 130' INT TERM HUP
mkdir -p "$folder"

if [ -z "$ANDROID_SERIAL" ]; then
  ready=$("$adb" devices | sed -n 's/^\([^ 	]*\)	device$/\1/p')
  case $(echo "$ready" | grep -c .) in
    0) ;;
    1) ANDROID_SERIAL=$ready; export ANDROID_SERIAL ;;
    *) echo "more than one device, choose one with ANDROID_SERIAL:" $ready; exit 1 ;;
  esac
fi
if [ -z "$ANDROID_SERIAL" ]; then
  image=$(cd "$sdk" && ls -d system-images/*/*/x86_64 2>/dev/null | tail -1)
  if [ -z "$image" ] || [ ! -x "$sdk/emulator/emulator" ]; then
    echo "no device, and the Android SDK has no emulator or no system image for x86_64"; exit 1
  fi
  echo "no device: starting an emulator"
  avd=$folder/avd/ntk.avd
  mkdir -p "$avd"
  target=$(basename "$(dirname "$(dirname "$image")")")
  printf 'avd.ini.encoding=UTF-8\npath=%s\ntarget=%s\n' "$avd" "$target" > "$folder/avd/ntk.ini"
  cat > "$avd/config.ini" <<END
AvdId=ntk
PlayStore.enabled=false
abi.type=x86_64
hw.cpu.arch=x86_64
hw.cpu.ncore=4
hw.ramSize=3072
hw.lcd.width=1280
hw.lcd.height=900
hw.lcd.density=160
hw.keyboard=yes
hw.gpu.enabled=yes
hw.gpu.mode=swiftshader
disk.dataPartition.size=2G
hw.initialOrientation=landscape
image.sysdir.1=$image/
tag.id=default
END
  wrap=; command -v steam-run >/dev/null && wrap=steam-run       # NixOS: the libraries it expects
  ANDROID_AVD_HOME=$folder/avd ANDROID_HOME=$sdk ANDROID_SDK_ROOT=$sdk $wrap "$sdk/emulator/emulator" -avd ntk \
    -no-window -no-audio -no-boot-anim -no-snapshot -no-metrics -gpu swiftshader -port 5580 > "$folder/emulator.log" 2>&1 &
  emulator=$!
  ANDROID_SERIAL=emulator-5580; export ANDROID_SERIAL
  i=0
  until [ "$("$adb" shell getprop sys.boot_completed 2>/dev/null | tr -d '\r')" = 1 ]; do
    i=$((i + 1))
    if [ $i -gt 300 ] || ! kill -0 "$emulator" 2>/dev/null; then echo "the emulator didn't start:"; tail "$folder/emulator.log"; exit 1; fi
    sleep 1
  done
  # Just booted, Android is slow, and its "isn't responding" would cover the tests: only
  # the program in front may read the clipboard.
  "$adb" shell settings put global hide_error_dialogs 1
  "$adb" shell am broadcast -a android.intent.action.CLOSE_SYSTEM_DIALOGS >/dev/null
fi

"$adb" install -r -g "$apk" >/dev/null || exit 1
"$adb" logcat -c
"$adb" logcat -v raw -s ntk:V AndroidRuntime:E DEBUG:F libc:F > "$log" 2>&1 &
reader=$!
set -- --es env "'NTK_RELIEF_FOLLOW_SYSTEM=0 NTK_REDUCED_MOTION=1 NTK_A11Y=0'"
[ -n "$words" ] && set -- "$@" --es args "'$words'"
"$adb" shell am start -S -n "$app/org.novatoolkit.ntk.NtkActivity" "$@" >/dev/null
i=0
until grep -q " tests, .* failed" "$log"; do
  if grep -q "backtrace:\|FATAL EXCEPTION" "$log"; then sleep 2; break; fi
  i=$((i + 1))
  [ $i -gt 900 ] && { echo "the tests hang"; break; }
  sleep 1
done
cat "$log"
grep -q " tests, 0 failed" "$log"
