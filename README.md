# UNDERTOW

A horror game we're making for a jam. You have three nights to clear out your grandma's flat. The building gets stranger every time you come back.

## Run it

1. Accept the GitHub invite. Install Git LFS and run `git lfs install`.
2. Clone this repo and run `git lfs pull` from the project folder. That grabs the maps, models and sounds.
3. Use UE 5.8 with the VS 2022 C++ build tools, Windows SDK and .NET Framework 4.8 SDK. Open `Undertow.uproject` and let Unreal rebuild the module if it asks.
4. Open `L_Undertow_Staging` in `Content/Maps`, hit Play and click **GRAJ**. The maps under `Content/QA` are there to test small things on their own.

**WASD** moves, **F** toggles the flashlight, **E** uses things, and **Q** holds your breath in the wardrobe. **Esc** pauses.

## Working on it

- The [map to-do list](Docs/Tasks_Friend.md) has the room plan. The [staging notes](Docs/Staging_Route.md) show how the game finds doors, lights and other useful spots.
- [Story and scene notes](Docs/Campaign.md), [sound credits](Audio/Raw/SOURCES.md), and [Blender files](Blender).
- Pull first and lock shared Unreal or Blender files before you edit them. A commit message like `fix the 3b door collision` is enough. Leave local build and cache folders out of Git.
