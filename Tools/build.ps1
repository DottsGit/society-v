param(
    [ValidateSet("SocietyVEditor", "SocietyV", "SocietyVServer")]
    [string]$Target = "SocietyVEditor",
    [ValidateSet("Development", "DebugGame", "Shipping")]
    [string]$Configuration = "Development",
    [string]$EngineRoot = "G:\Game Development\Engines\UE_5.9"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $RepoRoot "SocietyV.uproject"
$BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"

if (-not (Test-Path $BuildBat)) {
    throw "Unreal Build.bat not found at '$BuildBat'."
}

Write-Host "Building $Target (Win64 $Configuration) with UE 5.9..."
& $BuildBat $Target Win64 $Configuration "-Project=$UProject" -WaitMutex -FromMsBuild
if ($LASTEXITCODE -ne 0) {
    throw "UE 5.9 build failed with exit code $LASTEXITCODE"
}
Write-Host "Build succeeded: $Target Win64 $Configuration"
