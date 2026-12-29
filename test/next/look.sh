#!/bin/sh
# look.sh NAME SECONDS PROBE: one run on the Next in pinesy-harness, with a Lua probe. Prints the folder of the run.
# TE_HARNESS is the folder of pinesy-harness. TE_BUILD is debug or release. TE_HZ=60: 60 pictures a second.
# PINESY_HARNESS_IMAGES is where the harness makes its SD card images. TE_TAPE=no: the original is not on the card.
# TE_EXTRA: more options for MAME.
# TE_NET=yes: with the network, at real speed.
: "${TE_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for SD card images}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); build=${TE_BUILD:-release}
name=$1; seconds=$2; probe=$3
out=$root/build/test/next; mkdir -p "$out"; scn="$out/$name.scn"
[ -f "$out/tape.tzx" ] || cp "$root/original/Turbo Esprit - Side 1.tzx" "$out/tape.tzx"
cat > "$scn" <<END
put $root/build/$build/TurboEsprit.nex /te/te.nex
$([ "$TE_TAPE" = no ] || echo put $out/tape.tzx /te/tape.tzx)
autostart $([ "$TE_HZ" = 60 ] && echo 'OUT 9275,5: OUT 9531,5' || echo 'PRINT "50"')
autostart .cd "/te"
$([ "$TE_TAPE" = no ] || echo 'autostart MOVE "tape.tzx" TO "Turbo Esprit - Side 1.tzx"')
autostart .nexload te.nex
$([ "$TE_NET" = yes ] || echo "no-network
mame -nothrottle $TE_EXTRA")
seconds $seconds
timeout ${TE_TIMEOUT:-100}
END
TE_MAP="$root/build/$build/tmp/TurboEsprit.map" TE_TESTS=$here PINESY_HARNESS_PROBE=$probe PINESY_HARNESS_RUNS=$out \
    python3 "$TE_HARNESS/run.py" "$scn" > "$out/$name.out" 2>&1
image=$(readlink "$out/$name/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$name/latest"
