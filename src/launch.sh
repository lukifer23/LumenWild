#!/bin/sh
# goodluckOS 0.1.0 only. Launch through the existing supervisor. No persistent registration.
set -eu
cd /home/player/lumenwild
ctl=/usr/local/bin/appctl
case "${1:-}" in
 play) args="--play /home/player/.local/lumenwild";;
 verify) args="--verify /tmp/lw-check-$$";;
 single) args="--verify /tmp/lw-single-$$";;
 *) echo 'usage: sh launch.sh verify | play | single';exit 2;;
esac
runctl() {
 if [ "$(id -u)" = 0 ]; then "$ctl" "$@"; else doas "$ctl" "$@"; fi
}
[ -x "$ctl" ] || exit 2
sha256sum -c SHA256SUMS
[ -x ./lumenwild ] && [ -x ./tether ] || { echo 'Set executable bits on lumenwild and tether first'; exit 2; }
status=$(runctl status || true)
printf '%s\n' "$status"
printf '%s\n' "$status" | grep -q '^appd: running' || exit 3
printf '%s\n' "$status" | grep -q '^launcher cgroup: populated' || exit 3
if printf '%s\n' "$status" | grep -q '^application cgroup: populated'; then
 echo 'Exit the running game first.';exit 3
fi
prefix=''
if [ "$1" = single ];then prefix='env LW_SINGLE=1 ';fi
echo "Requesting $args as player"
runctl launch-application "${prefix}/home/player/lumenwild/lumenwild $args"
