param(
    [Parameter(Mandatory)]
    [string] $EnginePath,

    [ValidateSet('Campaign', 'Garden', 'Ledgers', 'Controls', 'All')]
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
$lighter = '-18,215,UT_Care_Lighter'
$key = '-1795,-610|-1795,-260|-1795,-28|-1880,110|-1985,158,UT_Care_BreakerKey|-1795,110|-1795,-100|-1795,-610|-1280,-610|-900,-610|-500,-610'
$station = '-500,-610|-500,-810|-500,-945,UT_Care_Chart|-500,-810|-500,-610'
$room31 = '600,-610|600,-808|564,-940,UT_Care_Letter|600,-808|600,-610'
$east = '930,-610|1320,-610|1470,-610,UT_Care_BreakerDoor|1660,-610|1725,-628,UT_Care_Fluid|1780,-589,UT_Care_Breaker|1780,-589,UT_Care_Breaker|1940,-610|2180,-610|2550,-610|2765,-535,UT_Care_Manifest|2765,-610|3240,-610|3600,-610|3790,-610|3845,-520,UT_Care_ArchiveIndex|3845,-610|4140,-610|4660,-610'
$records = '4765,-610|4765,-880|4765,-1090|5045,-1090,UT_Care_WrongFile|4765,-1090|4765,-880|4765,-610|5095,-610|5095,-485,UT_Care_Parcel|5095,-610|4605,-610|4605,-345|4605,44|5000,44,UT_Care_Switchboard|4605,44|4605,425|4605,625|5050,650,UT_Care_CallDesk'
$back = '4605,625|4605,310|4605,44|4605,-345|4605,-610|4140,-610|3790,-610|3430,-610|2960,-610|2630,-610|2630,-1000|2630,-1190|2630,-1415|2180,-1420|1650,-1420|1150,-1420|650,-1420|150,-1420|-350,-1420|-850,-1420|-1160,-1420|-1460,-1420'
$west = '-900,-610|-1080,-610|-1280,-610'
$service = '-3180,-610|-2860,-610,UT_Care_Tape|-2510,-610|-2285,-610|-1795,-610'
$laundry = '-1795,-1440|-2155,-1460,UT_Care_PlantDiagram|-1795,-1480|-1795,-1740'
$feed = '-1650,-1995|-1460,-1970,UT_Care_FeedValve'
$drain = '-1640,-1995|-1795,-1800|-2295,-1815,UT_Care_DrainValve|-1795,-1800'
$plant = '-1795,-2240|-1795,-2370|-1795,-2650|-1795,-2900|-2150,-3010,UT_Care_ReturnValve|-2150,-2858|-2620,-2858|-2800,-2858'
$therapy = '-3280,-2860|-3770,-2860|-4290,-2907,UT_Care_TreatmentRegister|-4010,-2800|-4010,-2510|-4010,-2290|-4285,-2200,UT_Care_LockerNotice|-4050,-2170|-3880,-2010|-3540,-2010|-3110,-1890,UT_Care_Locker31'
$shortcut = '-2970,-1880|-2970,-1620|-2970,-1370|-2970,-1160|-3230,-1160|-3535,-1160|-3545,-940|-3565,-785|-3565,-608'
$garden = '-1795,-610|-1795,-280|-1795,-90|-1795,500|-1795,557,UT_Care_Garden'
$greenhouse = '-1795,-280|-1795,-90|-1795,500|-2150,506|-2350,506|-2700,506|-3230,506|-3230,765|-3230,1085|-3230,1365|-2545,1375,UT_Care_SignalLog|-2010,1660,UT_Care_SignalLow|-2490,1650|-3150,1650|-3740,1665,UT_Care_SignalHigh|-3150,1650|-2780,1660|-2780,2010|-2780,2260|-3070,2410,UT_Care_SignalMid|-2970,2650|-2970,2900|-2970,3090|-3095,3380,UT_Care_LastLetter'
$final = '-3450,3430|-3800,3430|-4070,3430|-4450,3430|-4620,3350|-4610,2970|-4610,2530|-4610,2250|-4610,1510|-4610,1100|-4610,650|-4610,240|-4570,-160|-4570,-375|-4580,-585|-4820,-620|-4930,-555,UT_Care_Return'
$campaignRoute = @($lighter, $entry, $west, $key, $station, $room31, $east, $records, $back, $laundry,
    $feed, $drain, $feed, $plant, $therapy, $shortcut, $service, $greenhouse, $final) -join '|'
$campaignWaypoints = ($campaignRoute -split '\|').Count
$gardenRoute = @($entry, $west, $garden) -join '|'
$entranceLedger = '600,-610|930,-610|1320,-610|1320,-545,UT_Care_Ledger|1320,-610|930,-610|600,-610|-200,-610'
$echoLedger = '-1800,-610|-2380,-610|-2860,-610|-3420,-610|-4140,-610|-4390,-610|-4820,-620|-5016,-744,UT_Care_EchoLedger'
$ledgerRoute = @($entry, $entranceLedger, $west, $echoLedger) -join '|'

$cases = @(
    @{
        Name = 'Campaign'
        Args = @('-UndertowMenuFlow=play', '-UndertowTestIntro', "-UndertowCareRoute=$campaignRoute", '-UndertowCareScreen=CareHomeFullRoute')
        Expected = @('Menu QA: PASS Play hitbox', 'CareHome: intro ends, waking on the floor',
            'CareRoute: PASS interaction UT_Care_Lighter', 'CareRoute: PASS interaction UT_Care_BreakerKey',
            'CareStory: opened UT_Care_GateBreaker', 'CareRoute: PASS interaction UT_Care_Fluid', 'CareRoute: PASS wiring',
            'CareRoute: PASS interaction UT_Care_Chart',
            'CareRoute: PASS interaction UT_Care_Letter', 'CareRoute: PASS interaction UT_Care_Tape',
            'CareRoute: PASS interaction UT_Care_Parcel', 'CareStory: opened UT_Care_GateLaundry',
            'CareStory: reset UT_Care_GateTherapy', 'CareStory: opened UT_Care_GateTherapy',
            'CareStory: opened UT_Care_GateHydroReturn', 'CareStory: opened UT_Care_GateGlasshouse',
            'CareStory: opened UT_Care_GateMemorial', 'CareStory: opened UT_Care_GateEcho',
            'CareRoute: PASS interaction UT_Care_LastLetter', 'CareHome: crossed the return threshold',
            'CareHome: morning reveal', "CareRoute: PASS ($campaignWaypoints waypoints)")
        Timeout = 600000
    },
    @{
        Name = 'Garden'
        Args = @('/Game/Maps/L_CareHome', "-UndertowCareRoute=$gardenRoute", '-UndertowCareScreen=CareGardenRoute')
        Expected = @('CareRoute: PASS interaction UT_Care_Garden', 'CareRoute: PASS (12 waypoints)')
    },
    @{
        Name = 'Ledgers'
        Args = @('/Game/Maps/L_CareHome', "-UndertowCareRoute=$ledgerRoute", '-UndertowCareScreen=CareEchoLedgerRoute')
        Expected = @('CareRoute: PASS interaction UT_Care_Ledger',
            'CareRoute: PASS interaction UT_Care_EchoLedger', 'CareRoute: PASS (23 waypoints)')
    },
    @{
        Name = 'Controls'
        Args = @('/Game/Maps/L_CareHome', '-UndertowCareSmoke')
        Expected = @('CareSmoke: Walk PASS', 'CareSmoke: Game-only mouse mode PASS', 'CareSmoke: Light PASS',
            'CareSmoke: Hold breath PASS', 'CareSmoke: Ending guard PASS', 'CareSmoke: Expanded ending guard PASS', 'CareSmoke: Close note PASS',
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
    $timeout = 170000
    if ($check.ContainsKey('Timeout')) { $timeout = $check.Timeout }
    if (!$run.WaitForExit($timeout)) {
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
