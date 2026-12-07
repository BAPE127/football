#!/usr/bin/env bash
# Release smoke test: boots the ISO in PPSSPPHeadless and drives every mode with scripted button presses, asserting on [TAGS] in the log.
# usage: scripts/qa.sh            (fast checks, ~4 min)   QA_FULL=1 scripts/qa.sh   (adds a full CPU-vs-CPU exhibition game and a played Dynasty game)
cd "$(dirname "$0")/.."; H=${EMU_BIN:-/opt/ppsspp/build/PPSSPPHeadless}; ISO=${ISO:-CollegeFootballDynasty.iso}; mkdir -p test_out
SAVES=${SAVES:-/root/.config/ppsspp/PSP/SAVEDATA}; PASS=0; FAIL=0
clean(){ rm -rf "$SAVES"/CFD*; }
run(){ # name emu_sec "tokens"  -> test_out/qa_<name>.log
  local P; P=$(python3 tools/presses.py $3 2>/dev/null); local lim=$(( $2 * 4 + 60 )); timeout $lim $H $ISO --timeout-emulated=$2 --press="$P" ${SHOT:+--screenshot-at=$SHOT} > test_out/qa_$1.log 2>&1; }
check(){ # name logfile regex description
  if grep -qE "$3" test_out/qa_$2.log; then echo "PASS  $1"; PASS=$((PASS+1)); else echo "FAIL  $1   (expected /$3/ in qa_$2.log)"; FAIL=$((FAIL+1)); fi; }
nocheck(){ if grep -qE "$3" test_out/qa_$2.log; then echo "FAIL  $1   (found /$3/ in qa_$2.log)"; FAIL=$((FAIL+1)); else echo "PASS  $1"; PASS=$((PASS+1)); fi; }
clean
run boot 45 ""
check "boot: ISO boots to menu, teams read from disc" boot "\[TEAMS\] loaded 136 universities, 11 conferences \(source=disc"
check "perf: 30 fps virtual, no frames over 2 vblanks" boot "= 30.0 fps \| frames>2 vblanks=0"
# team creator -> persistence
run ed 14 "Dx4 X X X X X O w1 O"
check "save: custom data written" ed "\[CUSTOM\] saved 137 schools ok=1"
run ed2 4 ""; check "save: custom data reloads after reboot" ed2 "\[CUSTOM\] loaded saved edits \(137 schools"
# slots: activate slot 2 -> defaults; back -> saved edits
run slot 8 "Dx9 X D X"; check "slots: switching slot reloads data" slot "\[SAVE\] active slot 2"
run slot2 4 ""; check "slots: active slot persists across boot" slot2 "no saved edits"
clean
# dynasty: new, sim season
run dyn 14 "D X X X w0.5 Dx2 X"; check "dynasty: new dynasty created" dyn "\[DYN\] new dynasty year=2025"
check "dynasty: every school plays 12 games" dyn "games/team min=12 max=12"
check "dynasty: national champion crowned" dyn "\[DYN\] 2025 SEASON: champion="
run dyn2 10 "D X X X D X"; check "dynasty: continue + recruiting + new season" dyn2 "\[DYN\] new season 2026 begins"
clean
# road to glory: full sim career
RT=$(python3 - <<'PY'
t=["D","D","X","X"]+["D"]*8+["X"]
cyc=["D","X","X"]
t+=cyc*6+["X"]+["w0.4"]+cyc*32+["X"]
print(" ".join(t))
PY
)
run rtg 60 "$RT"; check "rtg: player created" rtg "\[RTG\] new career"; check "rtg: HS season -> college offers -> commit" rtg "\[RTG\] committed to"; check "rtg: full career to draft result" rtg "\[RTG\] CAREER COMPLETE"
clean
run tn 12 "Dx3 X X Dx3 X w1 T"; check "tournament: bracket built" tn "\[TOURN\] new 16-team"; check "tournament: sim to champion" tn "\[TOURN\] CHAMPION:"
clean
if [ -n "$QA_FULL" ]; then
  EMU=900 AUTO_TIMEOUT=300 scripts/run_auto.sh test_out/qa_game.log 2; check "exhibition: CPU game reaches FINAL" game "\[STATS\] FINAL"; check "exhibition: late frames" game "frames>2 vblanks=0"
  run dyng 700 "D X X X w0.5 E X $(printf 'X w15 %.0s' $(seq 1 45))"; check "dynasty: game played in 3D engine and recorded" dyng "\[DYN\] user game final"
  clean
fi
echo "---- $PASS passed, $FAIL failed"; [ $FAIL -eq 0 ]
