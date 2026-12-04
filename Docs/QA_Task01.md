# Task 01 QA status (flashlight slice)

Status: OPEN. Not compiled, PIE not run. Blocked on .NET Framework 4.8 SDK (UBT RulesError, NetFxSDK missing).

The producer ran the map generator against Unreal 5.8.4 in a disposable Blueprint-only project. The commandlet exited 0 and saved `/Game/QA/QA_Flashlight` in that project. The real Undertow map and character still need verification together after the C++ build.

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

## Background validation

The user is playing another game. Run Unreal checks without a visible window, input injection, or switching focus. Use an unattended commandlet for map and logic checks. If obtaining rendered evidence, use an offscreen game viewport and label it as such. Save the manual PIE run for a time when the desktop is available.

Run the standalone flashlight check from native PowerShell at the repo root. Set `$unrealEditor` to the absolute path of your UE 5.8 `UnrealEditor.exe`.

```powershell
$project = (Resolve-Path .\Undertow.uproject).Path
$logPath = Join-Path (Split-Path $project) 'Saved\Logs\QA_Flashlight_Standalone.log'
$arguments = @(
    ('"{0}"' -f $project)
    '/Game/QA/QA_Flashlight'
    '-game'
    '-UndertowQA'
    '-RenderOffscreen'
    '-Unattended'
    '-NoSplash'
    '-NoSound'
    '-ResX=1280'
    '-ResY=720'
    '-ExecCmds="t.MaxFPS 30"'
    ('-abslog="{0}"' -f $logPath)
)
Start-Process -FilePath $unrealEditor -ArgumentList $arguments -WindowStyle Hidden -Wait
```

Git Bash can rewrite Unreal's `/Game/` package arguments into Windows filesystem paths and trigger a map error dialog. If launching a native Windows executable from Git Bash, set `MSYS2_ARG_CONV_EXCL=/Game/` for the command to preserve the package path.

## Verified in unattended standalone

- The editor module built and the generated map loaded with the Undertow pawn and a 90-second battery.
- The scripted pawn walked from X=0 to X=453.32 cm and stopped at the test wall. The camera yaw and pitch both changed.
- A 10-second test battery dimmed at 2.49 seconds remaining, held its charge while off, and refused to light at zero. Reset restored 90 seconds.
- The corrected off, full and dim frames are under `Saved/Screenshots/QA/` at 1280 × 720. The engine quit cleanly. The retest log is `Saved/Logs/QA_Offscreen_Retest.log`.

Physical WASD, mouse, F and the low step still need a manual Play In Editor pass. The scripted check calls the pawn directly.
