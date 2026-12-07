#!/usr/bin/env bash
# usage: shot.sh <name> <emu_sec> <shot_sec> <press-list>   -> test_out/<name>.png  (+ log)
H=/opt/ppsspp/build/PPSSPPHeadless; mkdir -p test_out
timeout 120 $H CollegeFootballDynasty.iso --timeout-emulated=$2 --press="$4" --screenshot-at=$3:test_out/$1.png > test_out/$1.log 2>&1
