export NTK_RELIEF_FOLLOW_SYSTEM=0 NTK_A11Y=0 NTK_REDUCED_MOTION=1
echo "=== go"; h=0
for r in 1 2 3 4 5 6 7 8 9 10 11 12; do
  for d in x11 sway scaled; do rm -f /tmp/r-$d; (sh tests/desktop.sh $d build/bin/ntk-tests > /tmp/l-$d 2>&1; echo $? > /tmp/r-$d) & done
  i=0; while [ $i -lt 75 ]; do [ -s /tmp/r-x11 ] && [ -s /tmp/r-sway ] && [ -s /tmp/r-scaled ] && break; sleep 1; i=$((i+1)); done
  echo "=== round $r: $i s, $(cat /tmp/r-x11 /tmp/r-sway /tmp/r-scaled 2>/dev/null | tr '\\n' ' ')"
  grep -E 'FAIL|cxx:[0-9]' /tmp/l-x11 /tmp/l-sway /tmp/l-scaled
  if [ $i -ge 75 ]; then
    for d in x11 sway scaled; do echo "$d: $(tail -n 1 /tmp/l-$d)"; done
    for p in $(pgrep -x ntk-tests); do timeout -k 5 90 lldb -b -p $p -o 'thread backtrace 1 -c 45' -o detach 2>&1 | grep 'frame #' | cut -c1-230 | head -50; echo "--"; done
    pkill -9 -x ntk-tests; sleep 3; h=$((h+1)); [ $h -ge 3 ] && break
  fi
done
echo "=== end"
