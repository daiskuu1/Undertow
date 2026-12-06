# Night Critique Log

## Brain icon v1 (rejected)
- Read as a grey blob with scribbles, not a brain. Cracks spilled outside the shape; random zigzag folds; stem looked like a nose.
- Fix (v2): side-view anatomy (cerebrum, cerebellum, stem), smooth sine-based gyri, lateral sulcus arc, everything clipped to the silhouette.
- Lesson: procedural art must be clipped to a clear, recognisable silhouette first; detail second.

## Hand grip (static bake) — works
- Baking pose into vertices + removing finger bones finally keeps the fist closed in-game. Lighter still sits in front of the fingertips → sweeping placements.

## Lighter placement — batch 3 accepted (L61: 20,22,-4, yaw 90)
- First placement where the lighter sits in the cupped palm with fingers curled under it; lid + flame clear.
- Weakness: fingers read slightly behind the lighter, not wrapping its front. Future fix: rotate the hand mesh ~15° so the palm faces the camera more, or curl index/middle further in Blender.
- Lesson: +X moves the prop toward the fingertips (away from palm); palm is at lower X / higher Y in rig space.

## Insanity v1 captures (0.3 / 0.7 / 1.0)
- Brain icon: works. Readable, fills bottom-up, centred below crosshair. Keep.
- Screen effects: too subtle; frames nearly identical except lighter fringing. Dark scenes swallow colour gain.
- Fix v2: fringe ×2, red gain ×2.5, saturation boost, contrast ×2, vignette ×2. Re-capture to judge.

## Insanity v2 captures (0.3 / 0.5 / 1.0)
- Works: clear progression; red bleed + RGB-split flame at 0.5 reads "cool, not cheap". Brain icon fills correctly.
- Problem: at 1.0 the room goes near-black — player loses the scene, effect turns into blindness.
- Fix v3: vignette eased, +0.9 exposure bias scaled by insanity so geometry stays readable under the red.

## Insanity v3 (1.0) — accepted
- Room geometry readable under deep red; RGB-split flame + shimmering edges read as "cool". Brain fully red. Keep.
- Possible later: slight screen-space warp at peak (Ideas).

## Name + icon — accepted
- New displayed name: "Godziny Odwiedzin" (Visiting Hours) — ties to the twist (nobody comes; you never left the chair).
- Icon: empty armchair under one lamp, warm glow on near-black. Readable at 32px. Old icon backed up as Application_undertow_backup.ico.
- Not yet done: title art on the menu still says UNDERTOW (owner's art — will add a new title card rather than overwrite).

## Lore notes — partial fix
- Existing notes are well written but chain as fetch steps. First step: insanity now reveals reality lines in notes (cost + lens).
- Still open: notes are flat blocks on desks. Next: give key notes physical props and a one-word contradiction on re-read (dream tier "repeats").

## Dressing pass v1 (73 wall-edge props, 41 floors)
- Spawn-view capture can't judge it: start room too dark, props outside lighter radius. Not a failure, not a verification.
- Next: capture from a corridor/nurses' station with the lantern (HandShot=2) to judge density and whether it reads "abandoned" vs "random".
- Risk to check: props floating/clipping walls (spawned at floor top, no trace). Add a downward trace if any float.

## Lantern hold — accepted
- v1: attached to wrist bone → lay sideways under the hand. Fix: rig space, upright, at the fist (20,22,0). Now hangs by its bail, flame below. Keep.

## Headphones splash — accepted
- Clean centred icon + Polish line on black, fades into menu at 4.5 s. Verified via `-UndertowSplashShot`.
- Minor: icon a bit small; could be ~1.3× and text slightly larger. Low priority.

## Dressing check (lantern captures)
- Station view: doorway → moonlit room, lone wheelchair, debris in shadow. Reads "abandoned". Good.
- Common-room spawn faced a wall twice; blind yaw guessing wastes runs. Next time: compute yaw toward room centre from floor bounds.
- Wall-edge DR_ props not clearly visible in either frame; density may be too low to notice. Consider 2× density near doors.

## Fog pass (extinction 1.5, moon scattering 3) — Fog_station.png
- Good: the moon shaft through the station window is now a visible volumetric beam; the wheelchair silhouette in it is the strongest image in the game so far.
- Weak: the near room (left half of the frame) is crushed to black, which reads as empty rather than abandoned. Needs a faint bounce or clutter catching the lantern.
- Weak: the doorway floor shows only 2–3 papers. Raise paper and debris density at thresholds (queue item: clutter near doors).
- Lantern hold is still correct and upright.

## Doorway debris pass (DT_*, 127 props) — DoorDress_dining.png
- Good: papers, notepads and a rusted can sit on the floor at the dining threshold; it reads as people having passed through.
- Bad: cardboard_box_01 renders as a tall pale slab across half the doorway, has no collision (walk-through) and looks untextured. Removed from the doorway kit.
- Missed: the nurses' station door uses CR_Door* actors, not *_Frame0Top, so it got no debris. Hand-place a few there later.
- Station door (DTC_*, 4 props) — DoorDress_station2.png: binders and a notepad now spill across the threshold and catch the lantern light. Fixed.

## Title card (T_TitleMenu_GO)
- New copy of the owner's menu art with "GODZINY ODWIEDZIN" replacing UNDERTOW; original T_TitleMenu untouched.
- Weak: Georgia Bold serif doesn't match the owner's spiky hand-drawn button lettering (Chiller not installed). Owner may want to redraw the title in their own style.
- In-game (MainMenu_B.png): title reads cleanly over the backdrop; red on dark works. Faint grey mark left of "G" — likely a wall fixture in the title scene, not texture residue (cleared rect covered the old title). Recheck with a different camera frame later.

## Intro (UpdateIntro, 26.5 s)
- Already strong: nurse turns the chair to the window, footsteps, chair creak, light creep + breathing/heartbeat swell into whiteout.
- Considered adding the nurse voice, but S_CareHome_NurseGoodMorning / NurseCheck are used as later story beats; reusing them would blunt the payoff. Left as is.
- CORRECTION: the "pale slab" in the dining doorway is the back of PN_Piano (owner's map prop), not a cardboard box. Removing boxes from the doorway kit was harmless but not the fix. Left the piano alone. Option for the owner: rotate it so the keys face the corridor, or push it 40 cm into the room.
## Regression at insanity 0.7 (Regress_ins07.png)
- Red bleed, RGB fringe on the hand, and the half-filled brain icon all render. No new project errors in the log.

## Photo pickup (Photo_pickup2/3.png)
- Bug found: the pickup cone (dot > 0.93, 140 cm) was too strict. A clearly visible card 20° off-centre did not pick up.
- Fix: dot > 0.82 (~35°), 170 cm. Verified in-game: "Fotografia 1/5" note opens with the memory line.

## Creaky floors (walk test, -UndertowWalk)
- VERIFIED: walking the main corridor gave 4 creaks ~7 s apart (cells -14,-9,-4,2 on row -3). Sparse, as intended. Not yet judged by ear for volume.

## Ghosts (insanity 1.0 walk test)
- VERIFIED: ghost 11 shown at view dot -0.96 (directly behind), hidden by timeout ~5 s later. One event in ~90 s at max insanity: rare, as intended. "Looked at" path not yet exercised.

## Station near-room fill (DL_StationBounce, 18 lm warm, no shadows) — StationFill.png
- Better: left wall texture and brick lintel now read faintly instead of crushed black. Still dark; mood kept. Tagged UT_Care_Natural so CutPower leaves it on.
- VERIFIED "looked at" path (-UndertowSpin): ghost 0 shown at view dot -1.00, hidden ~2.3 s later as the view turned onto it. All three ghost paths confirmed.

## Letter re-read (Letter_reread.png, -UndertowReadLetter)
- VERIFIED: second read shows the past-tense letter ("przyjechałam... Nie odwróciłeś się od okna"). Text wraps cleanly in the note panel.

## Brain cracks (BrainCracks.png, insanity 0.8)
- VERIFIED: three dark fissures over the red fill, one per tier crossed. Readable at 64 px, not noisy. Could be 1 px thicker at 1080p+; judge on the owner's screen.

## Ghost footsteps idea
- Already implemented by the original code: PlayerStep queues an echo step (sometimes in sync, sometimes 0.18–0.34 s late) above stress 0.4, and a second one above 0.7. Echoes only follow real steps, so they stop when you stop. No change made.

## BUG in my own dressing scripts — rotator argument order (RotFix_dining.png)
- unreal.Rotator is (roll, pitch, yaw); scripts passed (pitch, yaw, roll), so all 203 DR_/DT_/DTC_ props had random PITCH (tilted into/out of floor) and no yaw variety.
- Fixed: all props upright with random yaw; 3 chairs deliberately toppled (roll 90); DR_25 faces the wall. Scripts now use keyword args.
- VERIFIED: dining threshold notepads lie flat, cans stand upright.

## Regression (~06:25, normal state, walk)
- Clean: no project warnings/errors. Only LogAudioMixerWasapi sample-rate mismatch (device 44.1 kHz vs engine 48 kHz) — hardware, harmless.

## Room-swap idea
- Already implemented by the owner's MutateBehindPlayer (tagged Repeats/Altered actors change when >4 m away and out of sight). No duplicate built. Possible tweak: also gate on Insanity so it scales with the new meter.

## Interrupted life — cold tea (TeaCup.png)
- VERIFIED: floral cup on saucer sits on dining table 0, catches lantern light; reads as tea left to go cold. Second cup on the nightstand at (-480,-400) not captured yet.
- NightCup.png: spawn was within pickup range of PH_Photo4 on the same nightstand; photo note covered the frame (second confirmation of pickup). Cup and photo share that nightstand: fine thematically (his cup, his photo).
- NightCup2.png: nightstand cup visible beside the bed headboard, small and half-hidden (fine as a quiet detail). Photo card glints on the stool in front, findable.

## Photo quest payoff (Photo_final.png, -UndertowPhotos=4)
- VERIFIED: 5/5 note reveals "starzec w fotelu... To ty. Ten sam fotel, w którym się obudziłeś." Whole side quest now verified end to end.

## Full intro run (no skip)
- VERIFIED: intro plays and hands over ("intro ends, waking on the floor" ~30 s). Only failures: optional profiler DLLs (aqProf, Vtune, PIX) not installed — harmless.
