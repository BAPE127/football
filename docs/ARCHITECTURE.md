# College Football Dynasty — Technical Architecture

## Decisions (technical assessment)
1. **Dev environment**: pspdev toolchain (psp-gcc 15.2, psp-cmake) — `scripts/setup_toolchain.sh` reproduces it.
2. **Rendering**: native PSP GU (sceGu/sceGum), 480x272, 32-bit double buffer + 16-bit depth in VRAM, 30 fps lock (2 vblanks/frame), fixed-step sim.
3. **Models/animation**: low-poly (~250–400 tris/player) built procedurally in code from articulated parts (head/torso/arms/legs), skeletal pose keyframes interpolated on CPU/VFPU. No external DCC dependency; asset packs can later supply binary `.cfm` meshes.
4. **Football physics**: 2D-plane sim on the field (x,z) with simple 3D ball ballistics; players are capsules with velocity/accel limits driven by ratings; tackles are probabilistic contests (tackle vs. break-tackle ratings). No general physics engine.
5. **Stadiums**: template-based (bowl / horseshoe / double-deck / open-end) built from a few strips of textured quads; crowd as texture strips; per-team colour/brand parameters from data.
6. **Budgets**: see `PERF_BUDGET.md`.
7. **ISO**: `scripts/make_iso.sh` → UMD_DATA.BIN + PSP_GAME/{PARAM.SFO,SYSDIR/EBOOT.BIN,USRDIR}; xorriso. Verified by booting the .iso in PPSSPPHeadless.
8. **Testing**: PPSSPPHeadless (software renderer, screenshot compare, stdout log). Controller feel, audio, TrimUI behaviour are **manual** and listed untested until done.
9. **TrimUI Smart Pro S**: runs PPSSPP via its own firmware; copy ISO into the PSP/PPSSPP ROM folder (folder name is firmware-dependent — check where existing PSP games live). Keep to stock PSP features (no kernel mode, no plugins).
10. **Data**: binary/CSV-driven. `data/*.csv` (conferences, teams, stadiums) compiled by `tools/` into packed `.bin` in USRDIR; user edits/saves are *overlay* files in `ms0:/PSP/SAVEDATA/CFDYNASTY*/`, never modifying disc data (disc0 is read-only). Custom teams/players get IDs >= 0x8000 and live in the overlay.

## Source layout
`src/core` loop/paths · `src/gfx` GU renderer, font · `src/input` · `src/audio` procedural SFX · `src/game` game states/football · `src/ui` · `src/data` DB loaders · `src/save` · `tools/` data+asset generators · `assets/usrdir` copied into ISO USRDIR.

## Licensing / branding
Real school names, conferences, colours are data. No logos/likenesses shipped; generic logo library + user asset packs (`USRDIR/packs/*`, `ms0:/PSP/GAME/CFD/packs`).
