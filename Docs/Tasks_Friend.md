# Tasks for teammate

## Setup (do first)
1. Accept the GitHub collaborator invite.
2. Install Git LFS, then run `git lfs install` once.
3. Clone the repo. Install Unreal Engine 5.8.
4. Before editing a .umap or .uasset, lock it: `git lfs lock <path>`. Unlock after pushing.

## Level and atmosphere
1. Greybox the building in UE: ground floor lobby, stairwell, lift shaft, 4 floors of corridor, grandmother's flat (3B), flat 4B.
2. Lighting: dim, cold fluorescent corridors; set up a few lights per floor that can flicker (we hook them to the AI later).
3. Exponential Height Fog and rain on windows (Niagara rain outside, droplets on glass material).
4. Collect free sounds (freesound.org, CC0 only): rain loop, foghorn, pipe knocks, footsteps on tile and wood, lift motor, radio static, door creaks. Put the raw files in `Audio/Raw/`.
5. Place hiding spots: wardrobes, beds, bathroom doors (just placeholders for now).

## Rules
- Small commits, clear messages.
- Pull before you start, push when done.
- Never commit Binaries/, Intermediate/, Saved/, DerivedDataCache/ (already ignored).
