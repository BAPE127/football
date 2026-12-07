# Status (only items verified in PPSSPPHeadless are marked done)

## Phase 1 — Technical foundation: DONE (headless-verified)
ISO build, boot at 30 fps, GU renderer + font, input, procedural audio.

## Phase 2 — 3D graphics engine: DONE as a viewer ("PLAY NOW (3D VIEWER)" menu item), headless-verified by screenshots
- [x] GU 3D pipeline: perspective camera, depth buffer, clip planes, software per-face lighting (no GE lighting), blob shadows
- [x] Field: mow stripes, yard/hash/side lines, yard numbers, end zones with team abbreviations, midfield logo, goalposts, pylons, benches, tunnel mouth, scoreboard with text, 4 floodlight towers
- [x] 4 stadium templates (bowl, double-deck, open-end horseshoe, steep oval) from one ring-profile generator; generated crowd texture in team colours
- [x] Day/night, clear/cloudy/light rain
- [x] Players: 16-box articulated models (helmet, mask, shoulder pads, jersey+number, pants, socks, cleats, gloves), 10 body types + per-player variation, 6 skin tones, 6 generic kits
- [x] 19 procedural animation clips (stand, walk, run, sprint, backpedal, 3-pt stance, QB dropback, throw, catch, block, tackle, dive, juke, spin, celebrate, fall, get-up, kick, intro) with pose blending; ball attaches to right-hand joint
- [x] 5 cameras (broadcast, gameplay, passing, defensive, replay orbit) with smoothed transitions
- [x] 5 offensive formations x 4 defensive fronts line up correctly (checked: shotgun/4-3 close-up; others only counted, see below)
- [x] Load: ~8.3k triangles/frame with 22 players + stadium (budget 12k)
Verified with screenshots in `test_out/` (not committed). Controls are in the in-viewer help (Select toggles).

### Phase 2 caveats (honest)
- Models are blocky box figures — correct proportions/animation but not final art. No textures on players.
- Only I-formation/other formation line-ups were not individually screenshot-inspected; templates 3 and 4 only seen at far broadcast distance.
- Shadows are blob shadows, not projected. No jersey-number mirroring check on all angles.
- Performance measured only as triangle count; headless runs unthrottled, so real 30 fps on PSP/TrimUI is UNVERIFIED.
- Crowd is a static texture (no animation). Stadiums are templates, not real-stadium replicas.
- Audio still tone/noise placeholders.

## Phase 3 (gameplay) — status
Implemented: rules engine (downs, scoring, XP/2pt, FG, punts, kickoffs, safeties, college OT, clock, penalties hooks), CPU play-calling, 22-player actors (OL/DL engagement, routes, man/zone/blitz, pass/catch/INT, tackles, kicks/returns), game-flow state machine (options, presnap call menu, live, result, halftime, final, pause), HUD, user controls.
Tested: ONLY CPU-vs-CPU autoplay in headless PPSSPP (full games to FINAL incl. OT). Latest run: 13-10, pass 12/15 227 yds, 21 rushes 158 yds, 2 punts, FG 1/1.
Known issues / UNVERIFIED:
- Balance is only roughly tuned (~7.5 yd/carry still high, 0 sacks/INTs/fumbles seen in sample); one sample game, seed not varied by run_auto SHIFT.
- User-controlled passing/running/defense, play-call menu, halftime/final screens, penalties, onside/kneel/spike were NOT screenshot- or hands-on verified.
- Real 30 fps on device unverified.

## NOT implemented yet
Team database, real menus, creators, Dynasty, recruiting, Road to Glory, tournaments, saves.

## Next: Phase 4 — university database, team select, presentation polish; plus Phase 3 verification/balance debt above
