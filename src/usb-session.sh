#!/bin/sh
# Run in the Tekko serial shell. One guest connection, or with --stay as
# many as needed until the computer closes the link.
set -eu
cd "$(dirname "$0")"
if ip -4 addr show lo | grep -q 'inet 127.0.0.1/' && ip link show lo | grep -qE '[<,]UP[,>]'; then
  exec ./tether "$@"
fi
# Only manage the known unconfigured state. Preserve custom configurations.
[ "$(id -u)" = 0 ] || exit 2
if ip link show lo | grep -qE '[<,]UP[,>]' || ip addr show lo | grep -q 'inet'; then
  echo 'Unexpected loopback configuration' >&2
  exit 2
fi
restore() {
  ip link set lo down
  ip addr del 127.0.0.1/8 dev lo 2>/dev/null || true
}
trap restore EXIT
ip link set lo up
ip -4 addr show lo | grep -q 'inet 127.0.0.1/' || exit 2
./tether "$@"
