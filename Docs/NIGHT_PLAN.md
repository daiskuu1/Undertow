# Night Plan — autonomous overnight pass (started 2026-12-06 ~04:00)

Owner asked for an autonomous loop until stopped. Read this first after any context reset.

## Ground rules
- No packaging, no commits unless the owner asks.
- Disk: ~22 GB free at start. Check `df` before big downloads. Licence-clean assets only (CC0 / Poly Haven / own synth).
- Owner authorised edits to the map and `UndertowCareHome*.cpp` (the other session's claim is overridden by the owner).
- Rename the *displayed* game only (title, window, icon, menu art). Do NOT rename the uproject or module.
- Every big change: build → capture → look → critique → note in `NIGHT_CRITIQUE.md`.
- Ideas not yet built go to `NIGHT_IDEAS.md`. Finished work goes to `NIGHT_CHANGELOG.md`.

## Design source
`Docs/DESIGN_CareHome.md` (11 sections). Owner overrides tonight:
- Insanity = overstress. Centre-screen **messed-up brain icon** that fills with colour as insanity rises
  (replaces the doc's "no visible meter"). Effects intense but "that's actually cool", not cheap static.
- Ghosts appear by chance, only outside the player's view; gone when looked at (doc §3, §6.3).
- Side quest: photo fragments of yourself in drawers / under rubble → reveals your face. Must be findable and pay off.
- Creaky floors nudge stress slightly. Sparingly.
- Cable repair locks the camera.
- "Best played with headphones" screen with icon at startup.
- New name + icon.

## Priority queue (top = next)
1. Hand: bake grip into vertices + strip finger bones so Unreal can't undo it; verify ONE capture; place lighter; oil lamp hold.
2. Camera lock during cable repair.
3. Overstress → insanity + brain icon + screen effects.
4. Ghost/presence pass: chance-based, off-view only, vanish on look.
5. Headphones splash screen.
6. Creaky floor boards (tagged zones, slight stress).
7. Photo-fragment side quest.
8. Lore: replace "block on a desk" notes with real props + meaningful text; reduce fetch-quest feel.
9. Abandoned-building dressing pass (research → clutter, decay, water damage, debris, tallies, name tags).
10. Sound pass (room tones, distance, layers by insanity §4.5).
11. Visual pass (post-process, lighting, materials) + intro animation.
12. New name + icon + menu art.
13. Loop: playtest captures, critique, refine.

## Known facts / gotchas
- Git Bash mangles `/Game/...` args → prefix `MSYS_NO_PATHCONV=1`.
- Python `print` does not reach console in -run=pythonscript; write to a file.
- Hand rig: finger curl = X axis negative; thumb fold = Z axis negative. Bone `forearm_R_end` carries ×100 import scale — attach props to Rig, not the bone.
- Re-importing a posed FBX onto `hands_Skeleton` snaps fingers back open (rest pose). Fix: bake to vertices, drop finger bones.
- Dev switches: `-UndertowHandShot=1|2`, `-UndertowLighter=x,y,z,p,y,r`, `-UndertowSkipIntro`, `-UndertowMenuFlow=play`.
- Compile: Build.bat UndertowEditor Win64 Development; captures via UnrealEditor.exe -game.
- GOTCHA: writing C++ `\n` through heredoc→python turns it into real newlines. Use chr(92) in a script file (see scripts/fixnl.py).
- GOTCHA: Poly Haven props: `/Props/X/X` is the MaterialInstance; the mesh is `/Props/X/X1`.
- Engine path: `C:/Users/david/Epic Games/UE_5.8/Engine/Binaries/Win64/` (not Program Files).

## Status (~05:45)
Done: 1–9, 12 (title card T_TitleMenu_GO), 10 partly (room tone), 11 partly (fog), intro reviewed (left as is).
Next:
- Verified: photo pickup, creaky floors, ghosts. Still to verify: letter re-read, room tone level by ear, ghost "looked at" path.
- Owner decisions: title font (serif vs their spiky style), PN_Piano back facing the dining doorway.
- Sound: directional distant layers (doors, wheelchair roll) panned by room.
- Near-room darkness: faint bounce near the station door.

## Status (~06:00)
Done since last status: photo pickup fixed + verified, creaks verified, ghosts verified, station fill light, distant wheel roll (verified).
Next:
- DONE: letter re-read verified.
- DONE: ghost "looked at" path verified.
- Owner decisions still open: title font, PN_Piano back in the dining doorway.
- GOTCHA: unreal.Rotator positional order is (roll, pitch, yaw). Always use keyword args.

## Status (~06:25)
All built systems verified in play except breath-hold (needs key input) and by-ear volume checks.
Next candidates: CC0 tableware (cold cup) download; whispers panned L/R at peak insanity; mirror/window reflection resident.

## Status (~06:45)
Done since last status: brain cracks + tier stings, ear breaths, breath-hold duck (untested), room-change insanity gate, rotator bug fixed (203 props), CC0 tea set + 2 cold cups.
Remaining ideas: mirror/window reflection resident; name-tag side quest; whisper resolving into a name (needs voice).
Owner decisions open: title font, PN_Piano back. Leftover broken downloads listed in MORNING_SUMMARY.md.
