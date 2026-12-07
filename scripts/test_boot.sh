#!/usr/bin/env bash
# Boot ISO in PPSSPPHeadless; capture log + screenshots. Usage: test_boot.sh [iso] [extra headless args...]
ISO=${1:-CollegeFootballDynasty.iso}; shift
H=${PPSSPP_HEADLESS:-/opt/ppsspp/build/PPSSPPHeadless}
mkdir -p test_out
$H "$ISO" --timeout-emulated=6 --screenshot-at=2:test_out/boot_2s.png,5:test_out/boot_5s.png --frame-stats "$@" 2>&1 | tee test_out/boot.log | tail -25
