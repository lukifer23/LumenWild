#!/bin/sh
# Install on the idle Tekko from a private staging directory beside psp-controls.cfg.
# Leave existing game overrides, shared settings, and saves alone.
set -eu
cd "$(dirname "$0")"
status=$(appctl status)
echo "$status" | grep -q '^launcher cgroup: populated'
if echo "$status" | grep -q '^application cgroup:'; then exit 1; fi
root=/home/player
dir=$root/.config/retroarch/config/PPSSPP
test -f "$dir/PPSSPP.opt"
echo '27959606a02207f4ef923d56dad016881b96f7c224c89d49252e39f9a9836ba2  psp-controls.cfg' | sha256sum -c -
grep -q '^auto_overrides_enable = "true"' "$root/.config/retroarch/retroarch.cfg"
set -- 'God of War - Chains of Olympus' 'Grand Theft Auto - Vice City Stories'
for game do
    test -s "$root/roms/psp/$game.cso"
    file=$dir/$game.cfg
    if test -e "$file" && ! cmp -s psp-controls.cfg "$file"; then
        echo "Keeping existing settings in $file" >&2
        exit 1
    fi
done
created1=''
created2=''
rollback() {
    for file in "$created1" "$created2"; do
        if test -n "$file" && cmp -s psp-controls.cfg "$file"; then rm "$file"; fi
    done
    sync
}
trap rollback EXIT
for game do
    file=$dir/$game.cfg
    if test ! -e "$file"; then
        tmp=$(mktemp "$dir/.tekko-pad-XXXXXX")
        if ! cp psp-controls.cfg "$tmp" || ! cmp "$tmp" psp-controls.cfg; then
            rm -f "$tmp"
            exit 1
        fi
        if test -e "$file"; then rm "$tmp"; exit 1; fi
        mv "$tmp" "$file"
        if test -z "$created1"; then created1=$file; else created2=$file; fi
    fi
    cmp psp-controls.cfg "$file"
    sha256sum "$file"
done
sync
trap - EXIT
