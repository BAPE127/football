#!/usr/bin/env bash
# Headless CPU-vs-CPU game. Usage: run_auto.sh <out.log> [quarter_idx_presses(left)] ; quarter list 1,2,3,5,7,10 min (default idx 2=3min). 
OUT=${1:-test_out/auto.log}; LEFT=${2:-2}
H=/opt/ppsspp/build/PPSSPPHeadless; mkdir -p test_out
SH=${SHIFT:-0}; P="$(python3 -c "print(round(1+$SH,2))"):0x4000:0.12,1.5:0x20:0.12,1.8:0x40:0.12,2.1:0x40:0.12"; t=2.4
for i in $(seq 1 $LEFT); do P="$P,$t:0x80:0.12"; t=$(python3 -c "print(round($t+0.3,2))"); done
for i in 1 2 3 4 5 6 7; do P="$P,$t:0x40:0.12"; t=$(python3 -c "print(round($t+0.3,2))"); done
P="$P,$t:0x4000:0.12"
OFF=${OFFSET:-0}; P=$(python3 -c "import sys;print(','.join('%.2f:%s:%s'%(float(a.split(':')[0])+$OFF,a.split(':')[1],a.split(':')[2]) for a in sys.argv[1].split(',')))" "$P")
timeout ${AUTO_TIMEOUT:-280} $H CollegeFootballDynasty.iso --timeout-emulated=${EMU:-2400} --press="$P" ${EXTRA} > "$OUT" 2>&1
