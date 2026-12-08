# College Football Dynasty (PSP)

`CollegeFootballDynasty.iso` — bootable PSP ISO (ISO9660, PSP_GAME/SYSDIR/EBOOT.BIN). Built with pspdev, C + GU, 480x272. Fictional/generic branding: real school names and conferences as text data, no logos or likenesses.

## Run on TrimUI Smart Pro S
Copy the ISO into PPSSPP's games folder and launch it from PPSSPP. Saves go to PPSSPP's memory stick `PSP/SAVEDATA/CFDSLOT<n>/`.

## Play calling
Pick a play with D-pad up/down (L/R = formation). The selected play's routes are drawn on the field in the colors of the throw buttons (X blue, O red, Square pink, Triangle green; run plays show the runner path and blocking arrows) and stay on screen until the ball is thrown. Defensive calls show no diagram yet.

## Modes
Play Now, Dynasty, Road to Glory, Tournament, Team/Player/Roster/Uniform creators, Realignment, Save Slots.

## Controls (verified against input code, not hand-tested)
- Menus: D-pad move, X confirm, O back. Save Slots: X activate, Triangle twice erase.
- In game: Start pause; D-pad Left/Right cycle camera: BEHIND OFFENSE (default, Madden-style: stick up = downfield), BROADCAST, SIDELINE; L/R triggers cycle formations at the play-call menu; R held = sprint.
- QB: X/O/Square/Triangle throw to the matching receiver icon; L throws the ball away. Ball carrier: Square juke, O spin, Triangle stiff-arm/block, X dive. Defense: Square switches player. Kick return: Triangle fair catch.
- Kicking (punt, kickoff, onside, FG, XP): a meter appears; press X when the bar reaches the green peak zone; stick up/down aims. Kick return: stick to run, Triangle = fair catch. Defending a field goal/extra point: you rush from the edge, X leaps to block. Punt defense: Square switches between returner and rusher.
- Select toggles CPU auto-play in Dynasty/RTG/Tournament hubs (dev aid).
- Exact button roles may differ on screen prompts; consult those.

## Honest status
See `../STATUS.md` and `QA.md`. Not tested on real hardware or by hand.
