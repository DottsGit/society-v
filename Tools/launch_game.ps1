param(
    [ValidateSet("Singleplayer", "HostMultiplayer", "JoinLocalhost")]
    [string]$Mode = "Singleplayer",
    [int]$ResX = 1920,
    [int]$ResY = 1080,
    [string]$EngineRoot = "G:\Game Development\Engines\UE_5.9"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $RepoRoot "SocietyV.uproject"
$EditorExe = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"

if (-not (Test-Path $EditorExe)) {
    throw "UnrealEditor.exe not found at '$EditorExe'."
}

$MapArg = "/Game/Maps/SocietyV_Main"
if ($Mode -eq "HostMultiplayer") {
    $MapArg = "/Game/Maps/SocietyV_Main?listen?Players=6"
} elseif ($Mode -eq "JoinLocalhost") {
    $MapArg = "127.0.0.1"
}

Write-Host "Launching Society V ($Mode) in standalone game window (${ResX}x${ResY})..."
Start-Process -FilePath $EditorExe -ArgumentList @(
    "`"$UProject`"",
    $MapArg,
    "-game",
    "-windowed",
    "-ResX=$ResX",
    "-ResY=$ResY",
    "-log"
)
