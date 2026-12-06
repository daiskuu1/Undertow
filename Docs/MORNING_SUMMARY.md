# Morning summary — overnight pass (2026-12-06)

Nothing was packaged or committed. Full detail: NIGHT_CHANGELOG.md, NIGHT_CRITIQUE.md, NIGHT_IDEAS.md, NIGHT_PLAN.md.

## Verified working in play
- Hand: static fist grip; lighter sits in the palm; oil lamp hangs upright.
- Cable repair locks the camera.
- Insanity (builds only when overstressed): red/RGB-split screen effects, brain icon fills and cracks per tier, one-shot sting per tier.
- Ghosts: rare, spawn only out of view, vanish when looked at or after 3–6 s.
- Creaky floors: sparse, slight stress.
- Photo side quest (5 pieces): pickup fixed (cone was too strict); verified through to the 5/5 reveal.
- Letter from K. changes to past tense on re-read.
- Distant wheelchair roll and room-tone hum (original synthesised sounds); panned ear breaths at peak insanity.
- Headphones splash; title menu now reads GODZINY ODWIEDZIN; new armchair icon.
- Doorway debris (126 + 4 props), station fill light, stronger moon fog shafts, a cold cup of tea left on a dining table (CC0 Poly Haven).
- Fixed my own bug: 203 dressing props were tilted (wrong rotator order); now upright, 3 chairs toppled on purpose, one chair facing the wall.

- Full intro still plays and hands over to gameplay.

## Built but not tested in play
- Breath-hold silences the in-head insanity layer (needs a key press).
- Sound volumes have not been judged by ear.

## Needs your decision
- Title font: I used Georgia Bold; it doesn't match your spiky button lettering. Your original art is untouched (`T_TitleMenu`), the new copy is `T_TitleMenu_GO`.
- The dining doorway shows the flat back of PN_Piano (your prop). Rotate it or push it into the room?
- Name-tag side quest: should the old man have a name, or should the tags just say "31"?
- Mirror ghost: worth the rendering cost of a reflection on the common-room mirror?

## Dev switches added (non-shipping only)
`-UndertowSpawnAt=x,y,z,yaw[,pitch]`, `-UndertowWalk`, `-UndertowSpin`, `-UndertowReadLetter`, `-UndertowPhotos=N`, `-UndertowInsanity=0..1`, `-UndertowSplashShot`.

## Leftover files for you to delete (a safety check blocked me from removing them)
- `UndertowTools/downloads/tea_set_01/textures/*.exr_` and `*.jpg_` — 4 broken duplicates from a failed download (line-ending bug). The good copies are in `tea_set_01/clean/`.
