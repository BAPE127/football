#!/usr/bin/env bash
# Builds a PSP UMD-style ISO: UMD_DATA.BIN, PSP_GAME/{PARAM.SFO,SYSDIR/EBOOT.BIN,USRDIR/...}
set -e
export PSPDEV=${PSPDEV:-/opt/pspdev}; export PATH=$PSPDEV/bin:$PATH
ROOT=$(cd "$(dirname "$0")/.." && pwd); B=$ROOT/build; S=$B/isoroot
DISC_ID=${DISC_ID:-ULUS10999}
rm -rf "$S"; mkdir -p "$S/PSP_GAME/SYSDIR" "$S/PSP_GAME/USRDIR"
cp "$B/cfd" "$S/PSP_GAME/SYSDIR/EBOOT.BIN"          # unencrypted ELF; PPSSPP loads it directly
[ -d "$ROOT/assets/usrdir" ] && cp -r "$ROOT/assets/usrdir/." "$S/PSP_GAME/USRDIR/"
[ -f "$ROOT/assets/iso/ICON0.PNG" ] && cp "$ROOT/assets/iso/ICON0.PNG" "$S/PSP_GAME/ICON0.PNG"
[ -f "$ROOT/assets/iso/PIC1.PNG" ] && cp "$ROOT/assets/iso/PIC1.PNG" "$S/PSP_GAME/PIC1.PNG"
echo "$DISC_ID|0000000000000000|0001|G" > "$S/UMD_DATA.BIN"
mksfoex -d MEMSIZE=1 -d BOOTABLE=1 -d PARENTAL_LEVEL=1 -d REGION=32768 -d VERSION=1 \
  -s DISC_ID=$DISC_ID -s DISC_VERSION=1.00 -s CATEGORY=UG -s PSP_SYSTEM_VER=6.60 \
  "College Football Dynasty" "$S/PSP_GAME/PARAM.SFO"
# dummy ICON0 optional
xorriso -as mkisofs -iso-level 1 -volid CFDYNASTY -sysid "PSP GAME" -publisher CFD \
  -o "$ROOT/CollegeFootballDynasty.iso" "$S" 2>&1 | tail -3
ls -la "$ROOT/CollegeFootballDynasty.iso"
