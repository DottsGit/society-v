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

Write-Host "1/6 Fetching CC0 2K Poly Haven photogrammetry PBR textures, 3D trees, cliffs, and boulders..."
& $Py (Join-Path $RepoRoot "Tools\fetch_polyhaven_assets.py")
& $Py (Join-Path $RepoRoot "Tools\fetch_rock_props.py")

Write-Host "2/6 Generating Civ V painterly cumulus clouds, water normals, and UI assets..."
& $Py (Join-Path $RepoRoot "Tools\generate_pbr_textures.py")
& $Py (Join-Path $RepoRoot "Tools\generate_water_waves.py")
& $Py (Join-Path $RepoRoot "Tools\generate_civ5_cloud_sheet.py")
& $Py (Join-Path $RepoRoot "Tools\generate_civ5_clouds_and_portraits.py")
& $Py (Join-Path $RepoRoot "Tools\generate_civ5_ui_art.py")
& $Py (Join-Path $RepoRoot "Tools\fetch_cc0_resource_art.py")
& $Py (Join-Path $RepoRoot "Tools\generate_civ5_exact_icons.py")
& $Py (Join-Path $RepoRoot "Tools\prepare_oil_portraits.py")
& $Py (Join-Path $RepoRoot "Tools\generate_v10_textures_and_icons.py")

Write-Host "3/6 Exporting Blender 5.3 Civ V Alpine Mountains, Classical City, Ruins, Barbarian Camps, 3D Portraits & Resource Props..."
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\generate_highpoly_assets.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\generate_detailed_miniatures.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_civ5_assets_v2.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\render_civ5_portraits.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_civ5_assets_v3.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_civ5_assets_v4.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_civ5_assets_v5.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_fast_trees_v7.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_v8_sculpted_assets.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_v9_cities_wonders_trees.py")
& $BlenderExe --background --python-exit-code 1 --python (Join-Path $RepoRoot "Art\Blender\scripts\build_v10_fidelity_overhaul.py")

Write-Host "4/6 Importing 2K PBR textures & photogrammetry glTF models into UE 5.9..."
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_import_and_build_assets.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3

Write-Host "5/6 Applying foliage masks, 2K terrain/river/city PBR polish, and sun exposure calibration..."
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/fix_materials_and_trees.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/polish_lookdev.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3

Write-Host "6/6 Importing Art Deco UI, photogrammetry boulders, sunlit cloud fog, and historical miniature units..."
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_upgrade_product_assets.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_polish_materials_and_units.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_civ5_visual_overhaul.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_import_civ5_icons_and_props.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_v3_visual_polish.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_v4_visual_polish.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_import_v9_assets.py") -unattended -nopause -NullRHI -nosplash -NoSound -stdout
Start-Sleep -Seconds 3
& $EditorCmd $UProject ("-ExecutePythonScript=" + ($RepoRoot -replace "\\", "/") + "/Tools/ue_import_v10_overhaul.py") -unattended -nopause -AllowCommandletRendering -nosplash -NoSound -stdout

Write-Host "Society V visual asset pipeline setup complete! Launch with: .\Tools\launch_game.ps1"
