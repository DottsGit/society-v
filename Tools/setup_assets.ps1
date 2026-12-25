param(
    [string]$EngineRoot = "G:\Game Development\Engines\UE_5.9",
    [string]$BlenderExe = "C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
$EditorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$UProject = ($RepoRoot -replace "\\", "/") + "/SocietyV.uproject"

if (-not (Test-Path (Join-Path $RepoRoot ".venv\Scripts\python.exe"))) {
    python -m venv (Join-Path $RepoRoot ".venv")
}
$Py = Join-Path $RepoRoot ".venv\Scripts\python.exe"
& $Py -m pip install --quiet numpy pillow

Write-Host "1/5 Fetching CC0 2K Poly Haven photogrammetry PBR textures & 3D trees/cliffs..."
& $Py (Join-Path $RepoRoot "Tools\fetch_polyhaven_assets.py")

Write-Host "2/5 Generating Civ V painterly cumulus cloud fog & water normal maps..."
& $Py (Join-Path $RepoRoot "Tools\generate_pbr_textures.py")
& $Py (Join-Path $RepoRoot "Tools\generate_civ5_cloud_sheet.py")

Write-Host "3/5 Exporting Blender 5.3 Classical City, Mountain, and Unit Squad FBX meshes..."
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\generate_highpoly_assets.py")

Write-Host "4/5 Importing 2K PBR textures & photogrammetry glTF models into UE 5.9..."
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_import_and_build_assets.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout

Write-Host "5/5 Applying foliage masks, 2K city/mountain PBR polish, and sun exposure calibration..."
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/fix_materials_and_trees.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/polish_lookdev.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout

Write-Host "Society V visual asset pipeline setup complete! Launch with: .\Tools\launch_game.ps1"
