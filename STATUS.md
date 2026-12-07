# Status (only items verified in PPSSPPHeadless are marked done)

## Phase 1 — Technical foundation: DONE (headless-verified)
- [x] pspdev toolchain + psp-cmake build (EBOOT.PBP intermediate)
- [x] `CollegeFootballDynasty.iso` built by `scripts/make_iso.sh` (UMD_DATA.BIN, PARAM.SFO CATEGORY=UG, SYSDIR/EBOOT.BIN)
- [x] ISO boots in PPSSPPHeadless; steady 30 fps (30 framebuffer switches/s)
- [x] GU init, gradient/rect/text rendering (generated font atlas), main menu shell — screenshot checked
- [x] Controller input: D-pad down x2 + Cross changed selection and fired action (scripted `--press`)
- [x] Procedural audio thread: output non-silent in `--dump-audio` capture

## Not verified (needs real device/manual)
- Analog stick feel, audible audio quality, TrimUI Smart Pro S behaviour, real-PSP-hardware performance (headless runs unthrottled).
- ISO is an unencrypted ELF EBOOT.BIN: works in PPSSPP, not on real PSP hardware.

## NOT implemented yet
3D engine, players, stadium, football gameplay, teams DB, all menus beyond the shell, Team/Player/Uniform creators, Dynasty, recruiting, Road to Glory, tournaments, save system, music/crowd audio, logos.
Menu entries currently show "not implemented yet".

## Next: Phase 2 (3D field, camera, procedural player models, animation)
