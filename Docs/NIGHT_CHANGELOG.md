# Night Changelog

## 2026-12-06 ~04:00
- Thunder: storms every 60–120 s (was 18–45 s), thunder 25–40 % volume (was 50–90 %), window lightning flash ×1.7 brighter.
- Closet: chair moved off the closet door; wall clock moved clear of the door frame.
- Piano: full 132 s song (was cut to 112 s). Old clip backed up as `S_CareHome_Piano_short_backup.wav`.
- Hand: grip baked into vertices, finger bones removed (`hands_static.fbx`) so Unreal can't snap fingers open. Verification pending.
- Cable repair: mouse look blocked while the wiring menu is open (movement was already locked). Compile pending.

## 2026-12-06 ~05:00
- Hand: static grip verified in-game (fingers stay curled). Lighter baked at 20,22,-4 yaw 90 — sits in the cupped palm.
- Cable repair: camera look locked while wiring (compiled).
- Insanity: new value that builds only while stress > 0.82 (overstress), drains slowly. Dev switch `-UndertowInsanity=0..1`.
- Brain icon (centre, below crosshair): grey outline appears when overstressed, red fill rises bottom-up with insanity, pulses with heartbeat.
- Insanity screen FX v3: red bleed, oversaturation, RGB-split fringe, pulsing vignette, grain, bloom spikes; exposure lifted so room stays readable.
- Ghosts: rare single events, spawned only outside view, vanish when looked toward or after 3–6 s; 45–90 s cooldown; chance scales with stress/insanity; near-sighting spikes stress.
- Creaky floors: ~1 in 6 floor cells (250 cm grid) creak underfoot, +0.025 stress, 6 s cooldown, quieter when walking slowly.
- Headphones splash: 4.5 s card with icon + "Najlepiej grać w słuchawkach" before the title menu.
- Photo side quest: 5 torn photo pieces (`UT_Care_Photo`) — closet rubble, nurses' station drawer spill, common-room drawer, entrance counter, resident nightstand. Look at one up close to pick it up; each shows a memory note; 5/5 reveals you are the old man in the starting chair. Finding one lowers stress and insanity. In-game verification pending.
- Rename: displayed title "Godziny Odwiedzin" (DefaultGame.ini), new armchair icon (Build/Windows/Application.ico). Project/module names unchanged.
- Lore lens: at insanity > 0.5 every note gains a bracketed line bleeding through from the real, intact care home (nurse remarks about "the man in the chair"). Rewards risky/fast play per design doc §4.3.
- Dressing: 73 debris/furniture props (`DR_*`) along room walls in 41 floors (boxes, rusted cans, notepads, binders, crates, food cans, enamel pots, some toppled chairs). Visual verification pending.
- Lantern: now hangs upright from the fist by its bail (attached to rig, not the wrist bone).
- Sound: original synthesized in-head loop (6.2 kHz ring + breathy whisper bed, `S_Insanity_Head`), centred 2D, fades in above insanity 0.3. Design §4.5 tier 3.
- Splash verified in-game. Dev switch `-UndertowSplashShot` (screenshot at 2 s, auto-exit).

## 2026-12-06 (cont.)
- Fog: extinction 1.5, moon volumetric scattering 3 — station window now casts a visible moon shaft.
- Doorway debris: 126 small props (`DT_*`: notepads, binders, rusted cans, food cans) scattered on both sides of every `*_Frame0Top` doorway. Cardboard boxes removed from this kit (rendered as a walk-through slab).
- Nurses' station doorway: 4 hand-placed props (`DTC_*`).
- Title menu: new card `T_TitleMenu_GO` ("GODZINY ODWIEDZIN"), loaded first with fallback to the owner's original `T_TitleMenu` (untouched). Verified in-game.
- Lore: the letter from K. changes on re-read to past tense ("przyjechałam... Nie odwróciłeś się od okna") — she came and you never noticed. Compiled; in-game read not yet verified.
- Sound: original synthesised room tone `S_RoomTone_Hum` (50 Hz mains hum that slowly breathes, brown air bed, distant pipe ticks), 2D loop at 0.14 volume, ducks to 40 % as insanity rises so the in-head loop takes over. Compiled; not yet heard in play.
- Photo side quest: pickup cone widened (0.93→0.82, 140→170 cm) so a visible card is picked up; VERIFIED in-game (Fotografia 1/5). Dev switch `-UndertowSpawnAt` now takes an optional 5th value (pitch).
- Creaky floors VERIFIED in play (4 creaks over a corridor walk). Added creak log line and dev switch `-UndertowWalk` (auto-walk forward).
- Ghosts VERIFIED in play (spawned behind the player, hid on timeout). Added ghost shown/hidden log lines.
- Lighting: faint warm shadowless fill `DL_StationBounce` near the nurses' station door so the near room has shape. Verified by capture.
- Sound: original synthesised distant wheelchair roll `S_Distant_WheelRoll` (rumble, faint squeak, tile ticks), played every 50–110 s from 9–15 m behind or beside the player. Positional "someone is here" cue, never seen.
- Wheel roll VERIFIED in play (fired once in a 100 s idle run). Volume not yet judged by ear.
- Ghost vanish-on-look VERIFIED. Dev switch `-UndertowSpin` (slow yaw rotation) added for testing.
- Letter re-read VERIFIED in play. Dev switch `-UndertowReadLetter` (reads the letter twice at 2 s).
- Insanity tier stings: a low, pitched-down knock plays once in your head each time insanity crosses 0.25 / 0.5 / 0.75 (deeper each tier). VERIFIED in play (single tier-2 sting at forced 0.6, no repeats).
- Brain icon cracks: one jagged dark fissure per insanity tier (0.25/0.5/0.75), drawn as HUD lines. VERIFIED by capture.
- Breath-hold release valve: holding breath ducks the in-head insanity layer to 15 % and room tone to 30 %, so only heartbeat and breath remain. Compiled; NOT verified in play (needs key input).
- FIX: 203 dressing props were tilted by a rotator-order bug in my scripts; now upright with random yaw, 3 chairs toppled on purpose, one chair facing the wall. Verified by capture.
- Peak-insanity ear whispers: above insanity 0.8, a low breath plays 60 cm to the left or right of your head every 12–25 s (reuses S_Breath). VERIFIED in play (2 events in 60 s at 0.9). Not judged by ear.
- Room changes behind the player (owner's MutateBehindPlayer) now also trigger when insanity > 0.3, not only stress > 0.46, so they continue after stress drops. Compiled; not verified in play.
- Interrupted life: CC0 Poly Haven tea_set_01 (3.5 MB) imported; cold cup + saucer on dining table 0 and a cup on a nightstand (`TS_*`, no collision). Dining cup verified by capture.
- Photo quest final reveal (5/5) VERIFIED in play. Dev switch `-UndertowPhotos=N` presets pieces found.
- Full intro (no -UndertowSkipIntro) verified to hand over to gameplay after tonight's changes.
