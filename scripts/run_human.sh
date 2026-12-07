#!/usr/bin/env bash
# Emulated-human game: YOU vs CPU, analog stick held forward via the QA hook, play calls by scripted presses.
# usage: run_human.sh out.log "<stick: lx ly>" [offset] [run-play-index]
OUT=$1; STICK=${2:-"0 -110"}; OFF=${3:-0}; PLAYIDX=${4:-7}
H=/opt/ppsspp/build/PPSSPPHeadless; D=/root/.config/ppsspp/PSP/CFDTEST; mkdir -p $D
SD=$(mktemp -d); echo "$STICK" > $D/STICK.TXT.$$; 
P="1:0x4000:0.12,1.8:0x40:0.12,2.1:0x40:0.12,2.4:0x80:0.12,2.7:0x80:0.12"
t=3.0; if [ -n "$RECV" ]; then P="$P,$t:0x40:0.12"; t=$(python3 -c "print(round($t+0.3,2))"); P="$P,$t:0x20:0.12"; t=$(python3 -c "print(round($t+0.3,2))"); NDN=6; else NDN=7; fi; for i in $(seq 1 $NDN); do P="$P,$t:0x40:0.12"; t=$(python3 -c "print(round($t+0.3,2))"); done; P="$P,$t:0x4000:0.12"
t=$(python3 -c "print($t+6)")
SEQ=(${PLAYIDX//,/ }); NS=${#SEQ[@]}
for c in $(seq 1 80); do IDX=${SEQ[$(( (c-1) % NS ))]}; for k in $(seq 1 $IDX); do P="$P,$t:0x40:0.08"; t=$(python3 -c "print(round($t+0.15,2))"); done; P="$P,$t:0x4000:0.1"; t=$(python3 -c "print(round($t+0.4,2))"); if [ -z "$NOSNAP" ]; then P="$P,$t:0x4000:0.1"; fi; t=$(python3 -c "print(round($t+8.5,2))"); done
P=$(python3 -c "import sys;print(','.join('%.2f:%s:%s'%(float(a.split(':')[0])+$OFF,a.split(':')[1],a.split(':')[2]) for a in sys.argv[1].split(',')))" "$P")
mv $D/STICK.TXT.$$ $D/STICK.TXT
timeout ${AUTO_TIMEOUT:-400} $H CollegeFootballDynasty.iso --timeout-emulated=${EMU:-700} --press="$P" ${EXTRA} > "$OUT" 2>&1
rm -f $D/STICK.TXT
