# Task 01 QA status (flashlight slice)

Status: OPEN. Not compiled, PIE not run. Blocked on .NET Framework 4.8 SDK (UBT RulesError, NetFxSDK missing).

## Startup map
`Config/DefaultEngine.ini` temporarily points at the engine template
`/Engine/Maps/Templates/Template_Default` because `/Game/QA/QA_Flashlight` does not exist yet.
Revert both map lines to `/Game/QA/QA_Flashlight.QA_Flashlight` once the QA map is generated and verified.

## Generate the QA map (after the build succeeds)
1. Build: `Build.bat UndertowEditor Win64 Development -Project=<repo>\Undertow.uproject`
2. Run `Scripts/Editor/make_qa_flashlight.py` via `UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script=<path> -unattended -nopause -nosplash`
3. Result: `Content/QA/QA_Flashlight.umap` (floor, walls, test wall 5 m ahead of spawn, low step, PlayerStart, dim sky light). Separate from the apartment map.

## Open the map
Content Browser > `Content/QA/QA_Flashlight`, double-click, then Play (PIE).

## Untested (all of it)
- Module compiles; Python script runs; map saves
- Spawn, WASD, mouse look, collision with walls and step
- F toggle; `UndertowBattery 10` dims at ~7.5 s, shuts off at 10 s; no drain while off; toggle rejected at zero
- `UndertowBattery 0` restores 90 s default
- Screenshots (off / on / dim) into `Saved/Screenshots/QA/`, QA evidence only
