#!/bin/bash
# next.sh NAME SECONDS 'LUA' [SCENARIO LINE ...]: one run on the Next in Pinesy.
# The log and the snapshots go to build/test/next/NAME.
cd "$(dirname "$0")/.." || exit 1
: "${PINESY_HARNESS:?set PINESY_HARNESS to the folder of pinesy-harness}"
: "${PINESY_HARNESS_IMAGES:?set PINESY_HARNESS_IMAGES to a folder for the clones of the SD card}"
name=$1 seconds=$2; export RR_DO=$3; shift 3
export RR_DIR=$PWD RR_NEX=$PWD/${RR_BUILD:-build}/${BUILD_TYPE:-debug}/RoadRunner.nex RR_MAP=$PWD/${RR_BUILD:-build}/${BUILD_TYPE:-debug}/tmp/RoadRunner.map
out=$PWD/build/test/next/$name; rm -rf "$out"; mkdir -p "$out"
export RR_LOG=$out/log PINESY_HARNESS_PROBE=$PWD/test/next.lua PINESY_HARNESS_RUNS=$out/runs PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES/$name
sed "s/^seconds .*/seconds $seconds/" "test/scenarios/${SCENARIO:-game}.scn" > "$out/run.scn"
# RR_HZ=60: the video goes to 60 Hz before the program starts
[ "$RR_HZ" = 60 ] && sed -i.bak 's/^autostart .nexload/autostart OUT 9275,5: OUT 9531,5\n&/' "$out/run.scn"
for l in "$@"; do echo "$l" >> "$out/run.scn"; done
trap 'rm -f "$(readlink "$out/runs/run/latest/sd.img")"' EXIT
"$PINESY_HARNESS/run.py" "$out/run.scn" > "$out/out" 2>&1 || { tail -5 "$out/out"; }
cat "$out/log"
