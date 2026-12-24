param(
    [string]$Filter = "SocietyV.",
    [string]$EngineRoot = "G:\Game Development\Engines\UE_5.9"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$UProject = Join-Path $RepoRoot "SocietyV.uproject"
$EditorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$ReportDir = Join-Path $RepoRoot "Saved\TestReports"

if (-not (Test-Path $EditorCmd)) {
    throw "UnrealEditor-Cmd.exe not found at '$EditorCmd'."
}

New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null
Write-Host "Running UE 5.9 Automation Tests matching '$Filter'..."
& $EditorCmd $UProject "-ExecCmds=Automation RunTests $Filter; Quit" -unattended -nopause -NullRHI -nosplash -NoSound "-ReportExportPath=$ReportDir" -stdout
if ($LASTEXITCODE -ne 0) {
    throw "Automation tests failed with exit code $LASTEXITCODE"
}
Write-Host "Automation tests completed successfully."
