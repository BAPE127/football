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

## Phase 4 (university database + team select) — status
Implemented & tested (screenshots + headless run): 136 FBS programs / 11 conferences (2025 alignment) in `assets/usrdir/data/teams.csv`, loaded from the disc at boot (`[TEAMS] ... source=disc teams.csv`), embedded fallback (regenerate with `tools/gen_teams.py`). Team-select screen (conference tabs L/R, scroll, page, random, OVR bar, stadium, colors, original generated emblems), wired into Play Now options (YOUR TEAM / OPPONENT; same-team blocked). Uniforms auto-generated from school colors, away kit when colors clash, home team's stadium template auto-selected, team OVR scales on-field player ratings.
Caveats / UNVERIFIED:
- Team OVR numbers are original game ratings, not real-world data; colors approximate. NO real logos/likenesses used (generated shield+abbr emblems); midfield logo is generic.
- Disc files must be UPPERCASE 8.3-style on the ISO (disc0: is case-sensitive; `cfd_asset_path` uppercases automatically). Modders replace `DATA/TEAMS.CSV`.
- Editing realignment/teams in-game (Team Creator) is Phase 5; no per-player rosters yet (ratings are team-OVR driven).
- Broadcast presentation polish (intro, replays, lower-thirds) NOT done. Stadiums are 4 templates, not real stadium replicas.
- Only 2-3 team matchups were exercised (OSU vs MICH full CPU game; select screens). Phase 3 balance/control verification debt still stands.

## Phase 5 (creators & editors) — status
Implemented: main-menu entries TEAM CREATOR, PLAYER CREATOR, ROSTER EDITOR, UNIFORM CREATOR, REALIGNMENT (`src/game/editors.c`, data layer `src/data/custom.c`).
- Team Creator: new team (copy of a template school) or edit any school: name, mascot, abbreviation, conference, primary/secondary color (RGB editor), overall, stadium template; regenerate roster; reset-all.
- Rosters: 25 starter slots per school (QB,RB,FB,3WR,TE,5OL,4DL,3LB,3CB,2S,K), generated deterministically from team OVR. Roster Editor / Player Creator edit name (text entry), number, overall, height, weight, skin tone with a rotating 3D preview. Roster names/numbers/ovr/body/skin now drive the on-field players (verified by `[ROSTER]` log: in-play kicker = roster K slot).
- Uniform Creator: per-school HOME/AWAY kit (helmet, jersey, pants, numbers, trim/gloves, socks, facemask) with 3D preview; used in games.
- Realignment: move any school between conferences, rename conferences, add conferences (max 16).
- Persistence: all edits saved to `ms0:/PSP/SAVEDATA/CFDCUSTOM/CUSTOM.DAT` (simple single file; verified save -> reboot -> load, incl. new team + conference move; "RESET ALL EDITS" deletes it). This is NOT the final multi-slot save system (Phase 8).
Tested: screenshots of team form, text entry, color editor, player editor, uniform editor, realignment; persistence across emulator runs; full CPU game with edited data.
Known gaps / UNVERIFIED:
- "Player Creator" and "Roster Editor" share one editor (Player Creator replaces a starter slot with a blank custom player); only 25 starters per team, no depth chart/bench, no position changes, no stat-based progression yet.
- Cannot delete a created team or conference, nor rename schools' stadium/real-name logos; no logo/emblem creator (emblems are generated from abbreviation+colors).
- Text entry is a simple per-character picker (usable but slow). Not tested on real TrimUI hardware.
- Uniform: no alternate helmet/stripe designs or numbers font choice, only colors.
- Realignment edits don't yet drive scheduling (Dynasty is Phase 6).
- Roster list screen was not individually screenshot-captured (player editor was).

## Phase 6 (Dynasty) — status
Implemented (`src/dynasty/`): NEW/CONTINUE dynasty (single save slot `ms0:/PSP/SAVEDATA/CFDDYN/DYNASTY.DAT`, autosaved every stage), team pick from the 136-school database, 14-week schedule (every school gets 12 games: round-robin/circulant conference games + non-conference fill, byes, home/away), play your game in the full 3D engine or sim it, sim week / sim to end of season, standings by conference, Top-25 rankings (rating from record, point diff, overall, prestige), league scores browser, schedule with results, roster view with class/overall/potential, conference championship games (conferences with 8+ teams), 12-team College Football Playoff (5 highest-rated conference champions + 7 at-large, seeds 1-4 get byes, R1/QF/SF/final) and ~28 bowl games (fictional names) for other bowl-eligible teams, season summary + history (champion, your record/result, titles), prestige updates, offseason with class progression (FR-SR, potential-driven), graduation, recruiting board (36 prospects, star-cost scholarship offers, commit odds tied to prestige) and AI recruiting classes, new season rollover (year 2025 start).
Tested (headless PPSSPP logs/screenshots): new dynasty, schedule screen, simming single games, full-season sim (all 136 teams played exactly 12 games; CCGs, CFP bracket, 28 bowls, champion crowned), season summary hub, recruiting board with offers, finish recruiting -> 2026 season with progression, continue-from-save, and CPU-controlled (auto-play) user games run through the real 3D game engine with results recorded back into the dynasty (two consecutive games).
Known gaps / UNVERIFIED:
- Only one season + one offseason cycle was simulated end-to-end; multi-year balance (prestige/ovr drift, parity) is NOT tuned or verified. Results of simulated games are a simple rating+noise model, not play-by-play.
- User-controlled (human) dynasty games were not hand-played in testing, only auto-play through the engine (same Phase 3 verification debt). The user team is always team 0 (home side labels) even in away games.
- No injuries, coach carousel, transfer portal, awards/Heisman, draft, depth-chart/position changes, or in-season recruiting. Roster is 25 starters only; recruits replace graduating starters at the same position (best-effort).
- Dynasty freezes conferences at creation (realignment edits during a dynasty are not supported); CFP/bowl pairings are rating-based, not conference-tied; CCG only for conferences with 8+ teams.
- Single save slot (multi-slot saves are Phase 8). SELECT in the hub toggles CPU auto-play (dev/coach mode).
- Not tested on real TrimUI hardware.

## NOT implemented yet
Road to Glory, tournaments, saves.

## Next: Phase 7 — Road to Glory + Tournament modes; plus Phase 3-6 verification debt above
