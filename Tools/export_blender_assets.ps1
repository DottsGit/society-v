param(
    [string]$BlenderExe = "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$ScriptPath = Join-Path $RepoRoot "Art\Blender\scripts\generate_starter_kit.py"

if (-not (Test-Path $BlenderExe)) {
    throw "Blender 5.3 not found at '$BlenderExe'. Pass -BlenderExe to specify path."
}

Write-Host "Running Blender 5.3 starter asset pipeline..."
& $BlenderExe --background --python-exit-code 1 --python $ScriptPath
if ($LASTEXITCODE -ne 0) {
    throw "Blender asset export failed with exit code $LASTEXITCODE"
}

Write-Host "Exported starter GLB meshes:"
Get-ChildItem (Join-Path $RepoRoot "Content\Meshes") -Recurse -Filter "*.glb" | Select-Object FullName, Length | Format-Table -AutoSize
