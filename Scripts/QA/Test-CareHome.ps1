param(
    [Parameter(Mandatory)]
    [string] $EnginePath,

    [ValidateSet('Campaign', 'Garden', 'Controls', 'All')]
    [string] $Suite = 'All'
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).Path
$editor = (Resolve-Path -LiteralPath (Join-Path $EnginePath 'Engine\Binaries\Win64\UnrealEditor.exe')).Path
$project = Join-Path $root 'Undertow.uproject'
$logDirectory = Join-Path $root 'Saved\Logs'
[void](New-Item -ItemType Directory -Force -Path $logDirectory)
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'

$entry = '-110,125|-110,-310|-200,-430|-200,-610'
$station = '-500,-610|-500,-810|-500,-945,UT_Care_Chart|-500,-810|-500,-610'
$room31 = '600,-610|600,-808|564,-940,UT_Care_Letter|600,-808|600,-610|-200,-610'
$west = '-900,-610|-1080,-610|-1280,-610'
$service = '-1800,-610|-2380,-610|-2650,-610|-2860,-610,UT_Care_Tape'
$final = '-3180,-610|-3420,-610|-4140,-610|-4390,-610|-4820,-620|-4930,-555,UT_Care_Return'
$garden = '-1795,-610|-1795,-280|-1795,-90|-1795,500|-1795,557,UT_Care_Garden'
$campaignRoute = @($entry, $station, $room31, $west, $service, $final) -join '|'
$gardenRoute = @($entry, $west, $garden) -join '|'

$cases = @(
    @{
        Name = 'Campaign'
        Args = @('-UndertowMenuFlow=play', "-UndertowCareRoute=$campaignRoute", '-UndertowCareScreen=CareHomeFullRoute')
        Expected = @('Menu QA: PASS Play hitbox', 'CareRoute: PASS interaction UT_Care_Chart',
            'CareRoute: PASS interaction UT_Care_Letter', 'CareRoute: PASS interaction UT_Care_Tape',
            'CareHome: crossed the return threshold', 'CareHome: morning reveal', 'CareRoute: PASS (28 waypoints)')
    },
    @{
        Name = 'Garden'
        Args = @('/Game/Maps/L_CareHome', "-UndertowCareRoute=$gardenRoute", '-UndertowCareScreen=CareGardenRoute')
        Expected = @('CareRoute: PASS interaction UT_Care_Garden', 'CareRoute: PASS (12 waypoints)')
    },
    @{
        Name = 'Controls'
        Args = @('/Game/Maps/L_CareHome', '-UndertowCareSmoke')
        Expected = @('CareSmoke: Walk PASS', 'CareSmoke: Game-only mouse mode PASS', 'CareSmoke: Light PASS',
            'CareSmoke: Hold breath PASS', 'CareSmoke: Ending guard PASS', 'CareSmoke: Close note PASS',
            'CareSmoke: Reveal PASS', 'CareSmoke: Credits PASS')
    }
)

foreach ($check in $cases) {
    if ($Suite -ne 'All' -and $Suite -ne $check.Name) { continue }

    $log = Join-Path $logDirectory "Care-$($check.Name)-$stamp.log"
    $arguments = @("`"$project`"") + $check.Args + @(
        '-game', '-RenderOffscreen', '-Windowed', '-Unattended', '-NoSplash',
        '-ResX=1280', '-ResY=720', "-abslog=`"$log`""
    )
    $run = Start-Process -FilePath $editor -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$run.WaitForExit(170000)) {
        Stop-Process -InputObject $run
        throw "$($check.Name) timed out. See $log"
    }
    if ($run.ExitCode -ne 0) { throw "$($check.Name) exited with $($run.ExitCode). See $log" }

    $result = Get-Content -LiteralPath $log -Raw
    foreach ($expected in $check.Expected) {
        if (!$result.Contains($expected)) { throw "$($check.Name) is missing '$expected'. See $log" }
    }
    if ($result -match '(CareRoute: FAIL|CareSmoke:.+FAIL|Failed to compile Material /Game/CareHome|Fatal error)') {
        throw "$($check.Name) reported an Unreal failure. See $log"
    }
    Write-Output "$($check.Name) passed. $log"
}
