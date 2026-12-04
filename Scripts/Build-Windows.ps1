param(
    [Parameter(Mandatory)]
    [string] $EnginePath,

    [ValidateSet('Development', 'Shipping')]
    [string] $Configuration = 'Shipping',

    [string] $ProjectPath = (Join-Path $PSScriptRoot '..\Undertow.uproject'),

    [string] $OutputDirectory
)

$ErrorActionPreference = 'Stop'
$project = (Resolve-Path -LiteralPath $ProjectPath).Path
$projectRoot = Split-Path -Parent $project
$uat = (Resolve-Path -LiteralPath (Join-Path $EnginePath 'Engine\Build\BatchFiles\RunUAT.bat')).Path

if (-not $OutputDirectory) {
    $name = 'Windows-{0}-{1}' -f $Configuration, (Get-Date -Format 'yyyyMMdd-HHmm')
    $OutputDirectory = Join-Path $projectRoot "Saved\Builds\$name"
}

$archive = [IO.Path]::GetFullPath($OutputDirectory)
if (Test-Path -LiteralPath $archive) {
    throw "Choose an empty build destination. This one already exists: $archive"
}

$arguments = @(
    'BuildCookRun'
    "-project=$project"
    '-target=Undertow'
    '-platform=Win64'
    "-clientconfig=$Configuration"
    '-noP4'
    '-unattended'
    '-utf8output'
    '-UbtArgs=-MaxParallelActions=3'
    '-build'
    '-cook'
    '-stage'
    '-pak'
    '-iostore'
    '-package'
    '-prereqs'
    '-archive'
    "-archivedirectory=$archive"
)

& $uat @arguments
if ($LASTEXITCODE -ne 0) {
    throw "Unreal packaging failed with exit code $LASTEXITCODE."
}

$executable = Join-Path $archive 'Undertow.exe'
if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) {
    throw "AutomationTool finished but Undertow.exe was not in $archive."
}

$credits = New-Item -ItemType Directory -Force (Join-Path $archive 'Licencje')
Copy-Item -LiteralPath (Join-Path $projectRoot 'Audio\Raw\SOURCES.md') -Destination (Join-Path $credits.FullName 'Dzwiek.md')
Copy-Item -LiteralPath (Join-Path $projectRoot 'Blender\Building\Textures\SOURCES.md') -Destination (Join-Path $credits.FullName 'Tekstury.md')
Copy-Item -LiteralPath (Join-Path $projectRoot 'Art\UI\SOURCES.md') -Destination (Join-Path $credits.FullName 'Interfejs.md')
Copy-Item -LiteralPath (Join-Path $projectRoot 'Art\UI\Grenze-OFL.txt') -Destination $credits.FullName

"Undertow: $executable"
