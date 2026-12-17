#!/bin/sh
# Use disposable profiles and the real executables. No physical serial ports.
set -eu
cd "$(dirname "$0")"
unset OUT LW_SINGLE LW_HALF_TEST LW_TAP_TEST LW_GHOST_TEST LW_CAPTURE LW_GUARD_WIDE LW_COURT
jobs=${LW_TEST_JOBS:-1}
case "$jobs" in [1-8]) ;; *) echo "LW_TEST_JOBS must be 1 through 8" >&2; exit 2 ;; esac
sh build.sh desktop
"${CC:-cc}" -O2 -std=c11 -DHEADLESS cavetest.c -lm -o build/cavetest
./build/cavetest
"${CC:-cc}" -O2 -std=c11 -DHEADLESS tidetest.c -lm -o build/tidetest
./build/tidetest
"${CC:-cc}" -O2 -std=c11 -DHEADLESS grovetest.c -lm -o build/grovetest
./build/grovetest
"${CC:-cc}" -O2 -std=c11 -DHEADLESS courttest.c -lm -o build/courttest
./build/courttest
"${CC:-cc}" -O2 -std=c11 -DHEADLESS partytest.c -lm -o build/partytest
./build/partytest
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) skytest.c $(pkg-config --libs sdl2) -lm -o build/skytest
./build/skytest
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) playtest.c \
  $(pkg-config --libs sdl2) -lm -o build/playtest
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) scoretest.c \
  $(pkg-config --libs sdl2) -lm -o build/scoretest
./build/scoretest
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) foleytest.c \
  $(pkg-config --libs sdl2) -lm -o build/foleytest
SDL_AUDIODRIVER=dummy ./build/foleytest
root=$(mktemp -d build/check.XXXXXXXX)
echo "Test data: $root"
# Only the compilers can run concurrently. Controller timing, profile
# writes and the TCP tests must still run in their original order.
pending=
batch=
size=0
run_batch() {
  failed=0
  for pid in $pending; do wait "$pid" || failed=1; done
  [ "$failed" = 0 ] || return 1
  for test_name in $batch; do
    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "build/$test_name" "$root/$test_name"
  done
  pending=
  batch=
  size=0
}
for name in lessontest lessonpad renderwalk polishtest minetest notetest worktest buildertest designtest planpad anglertest anglerpad herdtest herdpad outingtest outingpad railtest railpad contacttest sticktest beltpad bracetest mirrorpad songtest songpad lodgetest lodgepad firstlodge runtest runpad kittest kitpad turtletest turtlepad posttest postpad watchtest watchpad moontest moonpad menupace palmtest resttest hunttest relictest hudtest fieldtest fieldpad navpad nametest charttest porttest cloudtest classictest trailtest trailpad lighttest halltest hallpad portpad cachetest gatetest charmtest crewtest linktest shoretest voyagetest skifftest villagetest interactiontest milltest cooktest cookpad flighttest flightpad dueltest ringtest guardpad standbytest; do
  "${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) "$name.c" \
    $(pkg-config --libs sdl2) -lm -o "build/$name" &
  pending="$pending $!"
  batch="$batch $name"
  size=$((size+1))
  if [ "$size" = "$jobs" ]; then run_batch; fi
done
run_batch
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LW_HALF_TEST=1 ./build/dueltest "$root/half"
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy LW_TAP_TEST=1 ./build/dueltest "$root/taps"
"${CC:-cc}" -O2 -std=c11 -DHEADLESS bursttest.c -lm -o build/bursttest
./build/bursttest "$root/burst"
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) librarytest.c $(pkg-config --libs sdl2) -lm -o build/librarytest
./build/librarytest "$root/library"
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) soak.c $(pkg-config --libs sdl2) -lm -o build/soak
./build/soak "$root/soak"
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) recoverytest.c $(pkg-config --libs sdl2) -lm -o build/recoverytest
./build/recoverytest "$root/recovery"
python3 check.py
./build/lumenwild --cabin "$root/cabin"
./build/lumenwild --lodge "$root/lodge"
./build/lumenwild --village "$root/village"
./build/lumenwild --crossing "$root/crossing"
./build/lumenwild --panels "$root/panels"
./build/lumenwild --courtyard "$root/courtyard"
./build/lumenwild --fair "$root/fair"
./build/lumenwild --expedition "$root/campaign"
./build/lumenwild --lifecycle "$root/lifecycle"
if [ "$(uname -s)" = Linux ]; then
  "${CC:-cc}" -O2 -std=c11 -Wall -Wextra -DLW_HANDOFF $(pkg-config --cflags sdl2) \
    main.c $(pkg-config --libs sdl2) -lm -o build/handoff
  ./build/handoff --lifecycle "$root/handoff"
  sh replay.sh "$root/handoff" "$root/resume"
  "${CC:-cc}" -std=c11 -O2 -DHEADLESS savesummary.c -lm -o build/savesummary
  ./build/savesummary "$root/resume/"*.lw
  if ./build/savesummary "$root/resume/missing.lw" /dev/null; then exit 1; fi
fi
./build/lumenwild --grove "$root/grove"
./build/lumenwild --lagoon "$root/lagoon"
./build/lumenwild --glowdeep "$root/glowdeep"
./build/lumenwild --homestead "$root/homestead"
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
./build/lumenwild --check-host "$root/host" >"$root/host.log" 2>&1 &
host_pid=$!
trap 'kill "$host_pid" 2>/dev/null || true' EXIT
sleep 1
./build/lumenwild --check-guest "$root/guest"
wait "$host_pid" || { cat "$root/host.log"; exit 1; }
trap - EXIT
cat "$root/host.log"
./build/playtest "$root/session"
./build/playtest "$root/motion" --motion
./build/lumenwild --verify "$root/dual"
LW_SINGLE=1 ./build/lumenwild --verify "$root/single"
set -- "$root/dual/"*.bmp
test "$#" -eq 21
for scene in "$@"; do cmp "$scene" "$root/single/${scene##*/}"; done
for run in dual single; do
  awk -F, '
    NR==1 {next}
    NF!=16 || $7!=60 || $8>$9 || $9>$10 || $15>$16 {bad=1}
    ($1=="storm" || $1=="village") != ($14=="shoulder") {bad=1}
    seen[$1,$5]++ {bad=1}
    END {exit bad || NR!=17}
  ' "$root/$run/route.csv"
done
echo "PASS 21 identical captures, both terrain thread modes, 16 scene/range combinations"
