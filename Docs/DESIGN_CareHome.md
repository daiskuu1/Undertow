# Undertow — Design Document (Care Home direction)

This is the original care-home design brief. The current map, routes, and editor checks are in [the project guide](Tasks_Friend.md).

## 1. Pitch

You wake up in an abandoned, decaying care home. You don't know where you are, why you're here, or what happened. Nobody is near you. Something feels wrong, and the longer and deeper you go, the more your mind gives way.

In reality the care home is fully intact, lit and staffed. You never left your chair. The game ends when your heart gives out, and you are found dead in the same spot you started, even though as a player you walked through the whole building.

## 2. Genre and tone

- **Psychological horror.** The threat is your own mind, not a creature.
- **Reference: Scorn — for the feeling, not the look.** You wake already unsure where you are, and can only imagine what happened to the countless others who were here before you. No biomechanical art direction.
- **Not Silent Hill, not Slender.** No explained backstory, no clone of Slender's static overlay.
- Dark, but well-made ambience. Restraint over spectacle. Dread over jump scares.
- **No good ending.**

## 3. Core rule: the presence you never see

The "monster" is someone or something you feel but never confirm:

- a shape half-hidden in a doorway, behind a corner, at the edge of your vision — gone when you look straight at it;
- doors you closed are ajar, objects moved, a light that was on is off — only in rooms you've already left;
- a single step or breath behind and to the side, timed to silence, never looped early on.

**Rules:**
- No chase, no catch, no visible creature you can study.
- Cues are sparse, deliberate and tied to where the player is looking. Random noise everywhere becomes wallpaper.
- Rare, real proof (about once per stage, never on a schedule) so the player never concludes "it's harmless".

## 4. The insanity system (replaces the monster)

A **hidden** value. Never shown as a bar or number. The player reads it from their body and the world.

### 4.1 What raises it
- Moving fast / making noise
- Time spent in darkness, lingering, staring into the dark
- Going deeper into the building
- Being alone and still too long

### 4.2 What lowers it slightly
- Holding your breath / calming down
- Lit spaces that feel safe (they should still not be fully trustworthy)

It must react to **what the player does**, not tick up like a timer, and must occasionally drop so there is something to lose.

### 4.3 Slow vs fast — two ways to play
- **Slow / quiet:** fewer creaks, fewer triggers, a long gradual descent. Fewer but clearer cues — never "nothing happens".
- **Fast:** more sounds, first from a specific room, then from several directions, then from everywhere, until it plays over and over *inside your head*. You succumb much quicker; the gameplay is more intense as the character delves deeper into the darkness behind their eyes.
- Fast must stay tempting: at high insanity the "wrongness" also reveals truths (hints about where you really are). Insanity is a **cost and a lens**, not only a penalty.

### 4.4 How the player feels it
- Heartbeat rate and loudness
- Breathing becoming ragged
- How close and how "internal" sounds are

### 4.5 Sound layers by insanity
1. Localised, diegetic creaks and steps in specific rooms
2. Multiple directions at once
3. Non-diegetic: mono, centred, slightly distorted loops "in your head"

### 4.6 Original screen corruption (NOT Slender-style static)
Should feel like your body and eyes failing:
- vignette that breathes with the heartbeat, tunnel vision
- colour draining out
- edges smearing like tired eyes
- ringing that muffles real sound
- text in an **unknown language** and unfamiliar icons/glyphs flashing for single frames, mostly in peripheral vision
- subtle geometry warping at the peak

Unreadable text is intentional: players try to read it, which is more unsettling than explaining.

## 5. Dream-state world

The building is your brain trying to replay the true scene and slowly failing. Every room or object belongs to one of three tiers, swapped in as insanity rises:

1. **Repeats** — the same object, room or note appears where it shouldn't (same note, one word changed; same corner of a room in a different wing).
2. **Slightly off** — wrong angle, wrong count, a clock with the wrong numbers, a corridor a little too long.
3. **Outright wrong** — impossible geometry, doors leading back to where you started.

Repeats must look **deliberate**, never like lazy level design.

## 6. Setting: the care home

### 6.1 Why a care home (not a hospital)
- Hospital is the most overused setting and gives the twist away ("he's dying on the table").
- Care home is fresh, quieter, and makes "the countless before you" literal.

### 6.2 Opening beat
You wake and **simply stand up** — no wheelchair, no crutch. For a second it feels like freedom, then like a mistake. The player can't name what's wrong yet.

### 6.3 The countless before you
- **Faint illusions** of the residents who sat in the same chair or wheelchair before you: a shape in a chair that's empty when looked at directly, a reflection with someone else's posture, a second pair of slippers by your bed.
- Must stay **faint and rare**. If they become clearly visible, they turn into ghosts, which is a monster again.
- Traces everywhere: name tags overwritten many times, identical personal belongings in every room, tallies on walls.

### 6.4 Body "remembering" reality
Late in the game movement starts failing again: a limp, slower steps, needing to hold the wall. Builds toward the ending without telling.

### 6.5 Spaces (to be grey-boxed as solid, connected rooms)
- Resident rooms and corridors
- Common room (the start / end chair)
- Dining hall
- Nurses' station
- Night garden
- Deeper areas that shouldn't exist (basement levels, wings that loop)

### 6.6 Sensitivity
The horror comes from **loneliness and being forgotten**, never from mocking old age, dementia or the residents.

## 7. Ending

- Heart failure is the logical end of what the player has been feeling (heartbeat, breath, vision tightening) — not a cutscene from nowhere.
- Cut to reality: the care home is intact, lit and ordinary. A TV on low in the common room, a nurse doing routine rounds.
- You are in your chair, in the spot where you started. You have been gone for a while before anyone notices.
- No doctors rushing in. Just routine. That is the horror.

### 7.1 Seeding the twist (so it doesn't feel cheap)
- The starting chair glimpsed through windows and doorways throughout the game
- The same corner of the common room appearing in impossible places
- Lights, sounds or voices that belong to the "real", intact building bleeding through at high insanity

## 8. Player tools and HUD

- **No flashlight battery.** The light is a weak, narrow source (lamp, lighter or match) or reacts to the presence (flickers when it's near), so the light itself is a cue rather than a resource.
- **No persistent objectives, no waypoints, no distance markers.** Minimal or no guidance; uncertainty is the point.
- No visible insanity meter.

## 9. Mapping to the current project

### Keep / reuse
- Night lighting and exposure setup (outdoor and interior volumes)
- Head-bob, first-person hand, interaction (E), doors, drawers, light switches
- Breath-holding (Q) — becomes the main way to calm down
- Crisp HUD text rendering (for rare text, not objectives)
- EngineWire MCP connection, QA tooling and build scripts

### Retire (kept in git history)
- Apartment block, forest, cabin, pump house, breakwater map
- The Tenant (chase, hunt, catch, search) and the wardrobe catch test
- Lift chase and grab cutscene
- Bus intro and tree-fall cutscene
- Flashlight battery HUD, persistent objective, waypoints
- Grandmother / 3B / 25 November storyline

## 10. Build order

1. **This document** — agree on direction.
2. **Grey-box the care home**: one solid, connected floor (rooms, corridor, common room, nurses' station). Fixes the "cramped, disconnected" problems of the old map.
3. **Insanity prototype on that floor**: hidden value, slow vs fast behaviour, sound layers, original screen corruption, one or two faint illusions, one door that moves behind you.
4. **Playtest and judge**: is it actually unsettling? Is slow tense and fast intense? Is the meter readable without a bar?
5. **Expand**: more areas, dream-state tiers, deeper/impossible spaces.
6. **Ending and twist seeding.**
7. Polish: real assets, sound design, art pass.

## 11. Open questions

- Who is the protagonist (name, age) — shown or only implied?
- Exact light source (lamp, lighter, matches, none?)
- How long a full playthrough should be on slow vs fast play
- Whether the protagonist's own handwriting / belongings appear among "the others"
- Language/glyph set for the unknown text (invented script vs distorted Polish)
