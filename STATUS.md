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

## Phase 7 (Road to Glory + Tournament) — status
Road to Glory (`src/rtg/rtg.c`, engine hooks in `play.c`/`gamescene.c`): create ONE player (name, position QB/RB/WR/TE/DL/LB/CB/S, alignment slot, number, height/weight, skin), play high school senior season (6 games vs generated high schools), receive 5 college offers scaled to your performance, commit, then 4 college seasons (8 games each) and an NFL-draft outcome; XP/grades per game, spend XP on +1 OVR, offseason growth toward potential, season & career stats, career history; single save slot `ms0:/PSP/SAVEDATA/CFDRTG/RTG.DAT`. In played games AI coaches call all plays and YOU control only your player: QB (pass with face buttons), RB (AI handoff, you carry), WR/TE (you run your own route, X = call for ball), defenders (you control your player, no switching). Your custom player is temporarily inserted into the school's roster slot for the game and restored afterwards.
Tournament (`src/rtg/tourney.c`): 8/16/32-team single-elimination bracket, field = top seeds by overall or random, pick your team, bracket browser by round, play your game in 3D (or sim round / sim whole tournament), champion crowned, save/continue (`CFDTOURN/TOURN.DAT`).
Tested (headless PPSSPP): RTG: create player, played full HS game with the engine (stats pipeline recorded plays/carries/receptions; CPU-autopilot used for the controlled player), LB defense path, no-input human-mode game ran to completion, FULL career via sim (6 HS games -> offers -> commit -> 4 college seasons -> draft result -> history screen). Tournament: bracket creation/seeding screen, sim-whole-tournament to a champion, and two consecutive 3D rounds played through the engine with results advancing the bracket. Exhibition CPU-vs-CPU regression game gives the identical score as before these changes.
Known gaps / UNVERIFIED:
- Hands-on control of the focus player (analog/buttons) was NOT tested by a human; headless testing can only press buttons, so controlled-player behaviour was exercised only via CPU autopilot or no-input. Gameplay feel (e.g. WR route control, defender control, call-for-ball) is unverified.
- Stats: tackles/sacks/interceptions/receptions are attributed from engine events; QB sacks-taken, assisted tackles, pass breakups, special teams are not tracked. Grades are a simple formula; sim stats are synthetic.
- RTG simplifications: no recruiting minigame, no team-chemistry/playbook mastery, no academics, no injuries, no depth chart/position change; the draft result is a formula; the college schedule is random opponents (not a conference schedule) and does not feed Dynasty. High schools are generated placeholders (no real schools).
- Tournament: bracket view shows only the first 8 matches of a round (32-team first round is truncated on screen; results still computed). No conference-champion or custom bracket editing, single save slot.
- Both modes use the single-slot file saves; multi-slot saves are Phase 8. SELECT in the hubs toggles CPU auto-play/autopilot (dev/assist). Not tested on real TrimUI hardware.


## Phase 8 (optimization, multi-slot saves, packaging) — status
Done and tested (headless PPSSPP, `scripts/qa.sh`: 15/15 pass):
- Performance correction: through Phase 7 the game actually ran at ~20 fps (explicit double vblank wait plus the implicit one in sceGuSwapBuffers). Phase 8 replaced this with a hard 30 fps cap (>=2 vblanks per frame); measured 30 fps virtual with 0 frames over 2 vblanks in a played game. Game logic assumes dt=1/30.
- Multi-slot saves (`src/core/save.c`, menu SAVE SLOTS): each slot is a folder `ms0:/PSP/SAVEDATA/CFDSLOT<n>/` holding custom data, Dynasty, Road to Glory and Tournament files; last slot stored in `CFDSETT`. Verified: switching slots reloads data, a team created in slot 2 is absent from slot 1, active slot persists across reboot. X activates, Triangle twice erases, O backs out.
- Dynasty schedule: repair/retry so every school gets 12+ games (verified).
- ISO: `ICON0.PNG`/`PIC1.PNG` packaged; ISO9660 level 1, boots in PPSSPP.
Known issues / UNVERIFIED (honest list):
- Never run on real TrimUI hardware; only PPSSPPHeadless. Real-device frame pace and button feel are untested.
- Human hands-on control was never tested (headless can only inject button presses).
- Turnover tuning (done after the first Phase 8 push): root cause of "0 fumbles" was that the fumbler recovered his own ball instantly (he was never stunned). Fixed that, widened the defender interception window (1.4->2.4 yd, 0.22->0.45 base) and raised fumble odds (~1.2%->~5% per tackle, QB 12%). Result over 8 seeded CPU-vs-CPU games: 17 fumbles (4 lost) and 7 interception events (stat line shows 13 turnovers because fumbles lost on pass plays are counted in the "int" column). That is ~1.6 turnovers/game, close to college norms but from a tiny sample; not tuned further.
- Pass/rush tuning: per-play `[PL]` log lines added to measure it. Changes: completion chance now falls with air distance, AI QB no longer prefers deep targets, run blockers hold slightly longer, engaged (blocked) defenders can no longer make tackles, tackle odds/reach up, defender read delay shorter, ball carrier ~4% slower. Before: ~69% completions at ~21 yds/completion (~14 yds/attempt), 40% of runs stuffed at 0 yds with a few 60-90 yd breakaways. After (8 seeded CPU-vs-CPU games, 157 pass plays, 152 rushes): 61% completions, 7.2 yds/attempt, rushes 5.3 yds/carry (median 3, 9% of runs 20+ yds). Roughly FBS-like, but samples are small, one matchup (OSU vs MICH), short quarters, CPU vs CPU only; human-controlled play balance is unmeasured. Rushing still has slightly too many long breakaways.
- Saves are plain files in SAVEDATA folders, not the PSP savedata utility: no SFO/icons, so they do not appear in the XMB/PPSSPP save list (but persist in PPSSPP's memory stick folder).
- Multi-year Dynasty balance unverified; 32-team tournament round view shows only 8 matches; items listed in Phase 3-7 gaps above remain.

## Not implemented (full list, so nothing is implied)
Injuries, coach carousel, transfer portal, Heisman/awards, depth-chart editing, in-season recruiting, alternate helmet/stripe uniform designs, custom tournament brackets, PSP savedata-utility (SFO/XMB) saves, online/ad-hoc multiplayer, real-hardware verification, hand-played control verification, assisted tackles/special-teams stats, full 32-team first-round display.

## Human-control and breakaway tuning (after Phase 8)
- Breakaways: open-field tackle odds now rise with yards gained past the line (up to +12%). CPU rushing over the 8-seed runs: median 2-3 yds, ~5-9% of runs 20+ yds, averages between 3.4 and 5.3 yds/carry across repeat batches (that spread is sampling noise; each batch is only ~150 runs).
- Human control: found that stick direction is camera-relative (default BROADCAST camera looks across the field, so stick-up = toward the far sideline and downfield is stick left/right, like most sports games). Not changed. D-pad does not move players (analog stick only; D-pad left/right switch camera). Known UX risk on the TrimUI if its stick is not mapped to the PSP analog stick in PPSSPP.
- Test harness added: `scripts/run_human.sh` plus a QA input hook (`ms0:/PSP/CFDTEST/STICK.TXT`; absent in normal play) emulates a naive human who always pushes toward the goal with a weave and calls Inside Run. Over 6 games: 190 human runs averaged 3.7 yds (median 1, 49% stopped at or behind the line, 4% 20+) versus the CPU runner at ~6 (37 runs). So an unskilled straight-line human is worse than the CPU, which leaves room for skill (juke/spin/dive), but this is NOT a measurement of a real person: no human has played this. Passing/defense/kicking with a human controller are still unmeasured, and the emulated human never used juke, spin or sprint.

## Human-controlled passing and defense tuning
- Harness: QA hook value `"0 0 6"` in `ms0:/PSP/CFDTEST/STICK.TXT` (via `scripts/run_human.sh out.log "0 0 6" <offset> 0`) makes an emulated human QB (reads after ~1.4s, throws to the most open receiver 60% of the time, otherwise a random receiver), an emulated human receiver (runs to the ball), and an emulated human defender (covers the nearest receiver, then chases ball/carrier). Mode bits: 1 runner, 2 defender, 4 QB.
- Found and fixed: the user's defender had no assistance and was worse than the CPU defender it replaced (CPU offense averaged 11.9 yds/attempt against it vs 7.2 against an all-CPU defense). Added defender assists for the user-controlled defender only: +0.45 yd tackle reach, +10% tackle odds, -14% receiver catch odds when he is the nearest defender at the catch point. Result (6 games, ~50 attempts): 60-63% completions, 7-9 yds/attempt for the CPU offense, i.e. in line with the all-CPU baseline.
- Human QB (emulated): 81-88% completions; yards/attempt 4.5-5.8 because the scripted "human" only calls Quick Slants (short), so yardage here says little. Interceptions ~3% of attempts overall, fumbles about 1 per 20 plays.
- NOT fixed / emulation limits: the emulated QB never moves, so 15-25% of its dropbacks end in a sack (a real player can scroll out; real sack rate unmeasured). The emulated receiver and defender are perfect trackers or dumb chasers, never use dive/jump/sprint/juke buttons, and never switch players. Real-person passing and defense feel is still UNMEASURED. Reasonable difficulty on a real stick is unknown.

## Human-controlled kicking and special teams
- Finding: before this change a human had NO control over punts, kickoffs, onside kicks, field goals or extra points: every kick was fully automatic (CPU-style random). Only kick returns and fair catch (Triangle) were human-controlled.
- Added (user team only, not Road to Glory): a timing meter shown at the bottom of the screen. Press X when the bar reaches the green peak zone (peak = best). Stick up/down = aim (world Z; the orange tick shows it). If you never press, the kick happens at ~3.2 s with poor quality. Effects: punt/kickoff distance 0.80-1.10x (peak best), aim shifts the landing spot sideways (can go out of bounds), onside kick aim; FG/XP make chance x(0.62+0.43*quality) so a peak press is ~5% better than the CPU kicker and a bad press ~20-35% worse, plus a penalty for aiming away from center. CPU kicking is unchanged.
- Measured with an emulated kicker (QA hook 4th value: 1 = good timing mean 0.85, 3 = poor mean 0.5; `run_human.sh`; `[KL]` log lines): punt net average CPU 29.9-31 yds (n=21), emulated good human 28.1 (n=20) before the 0.78->0.80 distance tweak, poor 25.7 (n=22); kickoff start gain CPU ~54 yds vs good human 54.7-58.7 (n=3-6 only). Punt/kickoff after-tweak numbers were not re-measured with enough samples.
- UNVERIFIED / small samples: human field-goal accuracy at realistic distances (only 1 human FG under 40 and 3 at 50-60 happened; the CPU makes only easy ones), human extra points (no human TD happened in test games, so the XP meter path was never exercised), human kickoffs and onside kicks (n<=6), kick-return/fair-catch control by an emulated human, special-teams blocking/coverage. The meter was seen in a screenshot on a kickoff only. A real person's timing difficulty (1.3 s sweep, 20% green zone) is a guess and may need adjusting.

## Madden-style camera and play/route display
- Default camera is now BEHIND OFFENSE (elevated, behind the QB looking downfield; behind the defense when you defend). Because input is camera-relative, stick-up now means downfield by default (the earlier broadcast-camera control confusion no longer applies unless you switch camera with D-pad L/R). BROADCAST and SIDELINE remain as options. Verified by screenshots (pre-snap and live) in PPSSPP only.
- Offense play calls now draw the selected play on the field: receiver routes (colored per throw button, arrowheads, button tag), run path for the back and block arrows for runs, updated as you change play/formation; routes stay on screen during the play until the ball is thrown (remaining waypoints only). Verified for pass plays by screenshot; run-play diagrams, 2-point plays and the live-route fade were NOT visually checked. No defensive coverage diagram (zones/man lines), no hot routes, no audibles, no pre-snap motion, no Madden-style pass-protection menu. The menu panel still covers the right part of the field.
- This is a look-alike inspired by the reference screenshot, not a copy: no Madden assets, logos, or UI were used.

## Kick returns and special-teams blocking (partial)
- Found with `[KR]`/`[KL]` logging: CPU kickoff returns were far too short (avg ~8 yds from the catch point, so teams started around their own 11; real FBS ~22 yds / start near the 25-28). Changes: kickoff/punt coverage runs slower (0.68/0.85 of top speed instead of 0.97/0.9), returners run at full speed (1.0 instead of 0.88). Result over 8 seeded CPU-vs-CPU games: kickoff returns avg 17 yds, median ~14 (n=36, one 98-yd TD), average start about the own 21. Still a bit short, and the spread is narrow. Punt net average ~30 yds (unchanged, a bit low vs real ~38; punt return side was not tuned).
- Human-controlled returns: NOT measured. The emulated human returner (QA hook mode bit 2) got too few kicks to the user team (n<=6) to say anything; an earlier odd negative average came from the QA script running the wrong direction and was fixed in the harness, not the game. Fair catch (Triangle) works as before; no return-specific controls (no sprint-assist, no blocking-lane indicator, no return-juke tuning).
- Special-teams blocking (J_BLOCKRET wedge/return blockers, punt/FG protection and block attempts, kick coverage lanes): NOT tuned or measured beyond the coverage-speed change above. No punt/FG blocks or returns for TD have been measured as a rate.
- Also noted: a human kickoff with no meter press kicks ~10 yds shorter and gives the CPU returner almost nothing (by design: unpressed = poor quality), so the meter matters.

## Kick returns and special-teams blocking (second pass)
- BUG FIXED (human control): while a kick was in the air, a human-controlled returner was frozen in place (code steered him at zero speed toward the landing spot, overriding the stick). Now the stick moves him; with a neutral stick he drifts under the ball as an assist. This means human kick returns before this fix were effectively impossible until the catch.
- Measured with the emulated human returner (QA hook mode 3, receive-first games, 8 games): kickoff returns avg 12.5 yds from the catch (median 12.8, n=28) vs the CPU returner ~17 (n=36) and punt returns net ~23.5 yds (n=19) vs ~30 net for CPU punts; the emulated returner only runs straight with a weave and never uses juke/spin/sprint buttons, so a real player has room to do better. Fair-catch decision by the human is not emulated.
- NEW special-teams mechanic: kicks can now be blocked. Base chance punts 1.6%, field goals 2.4%, extra points 0.5%, plus +9% per unblocked rusher within 3.2 yds of the kicker/holder (this term never triggered in 81 CPU kicks, the line protection never breaks), plus extra risk when a human holds the kick past 1.5 s (+6%/s, so a no-press kick at 3.2 s is ~10% to be blocked). Blocked punts give the defense the ball at the line; blocked FG/XP are misses (no live-ball return of blocked kicks). Measured: 5-6 blocks in ~55 human punts at the earlier, higher base rates; rates after the final base-rate reduction were not re-measured, so treat 1.6%/2.4% as targets, not verified.
- NOT tuned/measured: return blocking quality (the wedge/J_BLOCKRET behavior), punt/FG protection as a pass-block simulation (rushers essentially never beat the line), onside kick recoveries, return touchdowns rate, kick-return penalties.

## Human special-teams blocking and onside kicks
- Findings before this pass: (1) a human on defense could not rush field goals/extra points at all (the controlled player was a back-line defender) or punts (control was locked to the returner); (2) onside kicks were recovered by the kicking team 28 of 30 times (93%; real ~10-15%) because recovery went to whoever stood nearest, and the kick-quality meter had no effect on onside kicks.
- Onside kick: recovery is now a roll: kicking team 4% + 16% x kick quality (peak press ~18-20%, bad press ~8-12%); a human hands-team returner near the ball cuts that (x0.7, x0.4 if he dives with X). Measured with the emulated human kicker (good/poor timing, 34 and 33 kicks, run before the final 0.04+0.16q constants): kicking team recovered 32% and 36% under the earlier 0.06+0.19q constants, i.e. higher than the formula (small samples, +-8%); final constants were NOT re-measured. Aim by stick still moves the kick sideways.
- Human field-goal/extra-point rush: you now control the edge rusher; stick to move, X to dive/leap. A leap within ~0.3 s of the kick while near the line and inside the kick's lateral width gives a 15% block chance; getting to the holder gives up to 35-60%; blockers assigned to you hesitate 0.7 s at the snap and you break free faster (+16%/tick). Emulated human rusher (leaps at launch): 1 block in 5 FG/XP attempts (n=5, meaningless sample).
- Punts: pressing Square before the snap-to-kick toggles between returner and edge rusher, but the human rusher essentially cannot reach the punter in time (stuck engaged ~14 yds away at launch; punt launch delayed to 1.4 s from 1.05 s). Human punt blocks are effectively impossible: NOT solved. CPU punts still have a 1.6% random block chance.
- Not tuned/measured: kickoff return blocking, the CPU onside decision, hands-team/onside defender controls beyond the dive discount, penalties (offside/roughing the kicker). The timing numbers above are from an emulated player, not a person.

## Tournament bracket scrolling (fix)
- The 32-team first round used to show only the first 8 of 16 matches. The bracket view now scrolls with UP/DOWN and shows "MATCHES a-b OF n". Verified by screenshot (32-team bracket scrolled to matches 5-12). This removes the "32-team round view truncated" known issue.

## Punt blocking and return blocking (second pass)
- Found: kick-return blocking was not physical. A return blocker "engaged" the first coverage player within 1.1 yds and that player could then never tackle for the rest of the play, while the blocker wandered off to the next one; engaged coverage players also kept running. Fixed: blockers now hold the block (and slow the coverage man), can be beaten using the same strength/shed rating contest as other blocks (about 5-7% per 0.15 s tick), then re-engage after 0.8 s; engaged coverage players are held in place. Coverage speed further reduced (0.62 of top speed on kickoffs).
- Return results (8 seeded CPU-vs-CPU games): kickoff returns avg 15.1 yds from the catch (median 15.0, n=43, no return over 24); emulated human returner 14.8 (n=31), same as the CPU. Real FBS averages ~22; the returns are still short and the spread is narrow (no breakaways in this sample), so the blocking/coverage model is not yet right. Punt return side not retuned; punt net still ~30 yds.
- Punt blocking: the punt now takes 1.9 s (was 1.05 s) so a rusher can actually get there (real ~2.0 s). On punts the human controls the EDGE-most rusher (Square before the snap toggles returner/rusher); the old selection picked the center lineman who sits on the long snapper and can never get through. Emulated human edge rusher who dives when within 5 yds: reaches 3.7-4.5 yds from the punter at launch; block chance 5% in range, 12% inside 4 yds, 35% inside 2.2 yds, +10% if diving: 3 blocks in 15 punts (20%) with the earlier +15% dive bonus, final +10% not re-measured. CPU punts: protection never breaks (0 free rushers in 25 punts), so CPU block rate is just the 1.6% roll (0 in 25).
- Still unverified: punt block/return touchdown frequency, roughing-the-kicker/running-into-kicker penalties (the punter can be hit by free rushers but no penalty is called), real-player timing difficulty.
