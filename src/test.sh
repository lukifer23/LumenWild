#!/bin/sh
# Use disposable profiles and the real executables. No physical serial ports.
# LW_TEST_JOBS suites compile and run together. Each owns its executable and
# data folder. Suites which share the TCP port follow one at a time.
# sh test.sh shared   skips the pool and uses the executables it left.
set -eu
cd "$(dirname "$0")"
unset OUT LW_SINGLE LW_HALF_TEST LW_TAP_TEST LW_GHOST_TEST LW_CAPTURE LW_GUARD_WIDE LW_COURT
jobs=${LW_TEST_JOBS:-4}
case "$jobs" in [1-9]|1[0-6]) ;; *) echo "LW_TEST_JOBS must be 1 through 16" >&2; exit 2 ;; esac
mkdir -p build
root=$(mktemp -d build/check.XXXXXXXX)
export root
echo "Test data: $root"
cat >"$root/suite.sh" <<'SUITE'
name=$1
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
log="$root/$name.log"
build() {
  case "$name" in
    desktop) sh build.sh desktop ;;
    cavetest|tidetest|grovetest|courttest|partytest|bursttest)
      "${CC:-cc}" -O1 -std=c11 -DHEADLESS "$name.c" -lm -o "build/$name" ;;
    mashtest)
      "${CC:-cc}" -O1 -g -std=c11 -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        $(pkg-config --cflags sdl2) "$name.c" $(pkg-config --libs sdl2) -lm -o "build/$name" ;;
    *) "${CC:-cc}" -O1 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) "$name.c" \
         $(pkg-config --libs sdl2) -lm -o "build/$name" ;;
  esac
}
play() {
  case "$name" in
    desktop|playtest) ;;
    cavetest|tidetest|grovetest|courttest|partytest|skytest|scoretest|foleytest) "build/$name" ;;
    dueltest) build/dueltest "$root/dueltest" &&
      LW_HALF_TEST=1 build/dueltest "$root/half" && LW_TAP_TEST=1 build/dueltest "$root/taps" ;;
    # The display library keeps a few blocks of its own until exit.
    mashtest) ASAN_OPTIONS=detect_leaks=0 "build/$name" "$root/$name" ;;
    *) "build/$name" "$root/$name" ;;
  esac
}
if build >"$log" 2>&1 && play >>"$log" 2>&1
then grep '^PASS' "$log" || echo "PASS $name"
else cat "$log"; echo "FAIL $name"; exit 1
fi
SUITE
# Tests share the thirty tick clock, never a file or a port.
if [ "${1:-all}" = all ]; then
printf '%s\n' desktop playtest mashtest cavetest tidetest grovetest courttest partytest skytest scoretest foleytest bursttest librarytest soak recoverytest shadetest crisptest darktest landtest undertest siegetest feeltest lessontest lessonpad renderwalk polishtest minetest notetest worktest buildertest designtest planpad anglertest anglerpad herdtest herdpad outingtest outingpad railtest railpad contacttest sticktest beltpad bracetest mirrorpad songtest songpad lodgetest lodgepad firstlodge runtest runpad kittest kitpad turtlepad postpad watchtest watchpad moontest moonpad menupace palmtest resttest hunttest relictest hudtest fieldtest fieldpad navpad nametest charttest porttest classictest trailtest trailpad lighttest halltest hallpad cachetest gatetest charmtest shoretest voyagetest skifftest villagetest interactiontest milltest cooktest cookpad flighttest flightpad dueltest ringtest guardpad standbytest |
  xargs -n 1 -P "$jobs" sh "$root/suite.sh"
fi
for name in cloudtest crewtest linktest posttest turtletest portpad; do sh "$root/suite.sh" "$name"; done
python3 check.py
"${CC:-cc}" -O2 -std=c11 -Wall -Wextra $(pkg-config --cflags sdl2) duopad.c $(pkg-config --libs sdl2) -lm -o build/duopad
sh duo.sh "$root/duo"
for route in cabin lodge village crossing panels courtyard fair expedition grove lagoon glowdeep homestead lifecycle; do echo "$route"; done |
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy xargs -I{} -P "$jobs" ./build/lumenwild --{} "$root/{}"
if [ "$(uname -s)" = Linux ]; then
  "${CC:-cc}" -O2 -std=c11 -Wall -Wextra -DLW_HANDOFF $(pkg-config --cflags sdl2) \
    main.c $(pkg-config --libs sdl2) -lm -o build/handoff
  ./build/handoff --lifecycle "$root/handoff"
  sh replay.sh "$root/handoff" "$root/resume"
  "${CC:-cc}" -std=c11 -O2 -DHEADLESS savesummary.c -lm -o build/savesummary
  ./build/savesummary "$root/resume/"*.lw
  if ./build/savesummary "$root/resume/missing.lw" /dev/null; then exit 1; fi
fi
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
