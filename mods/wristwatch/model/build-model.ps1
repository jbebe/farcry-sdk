<#
.SYNOPSIS
    Builds the worn watch into the layer: its model, skeleton and strap material, its archetype, and the
    numbers that place it on the arm.

.DESCRIPTION
    The scripts beside this one do the work, each saying what it makes. Reads the game's models from the
    install and the retail library and material files from the extracted game under tmp\; writes
    layer\mods, mount.json, fit.md, seats.json and the plugin's src\fit.h. With -Renders it also writes check renders of the built files.
#>
param(
    [string]$Game = 'C:\Games\Far Cry 2',
    [string]$Blender = 'C:\Programs\Blender 5.2\blender.exe',
    [string]$Renders
)
$ErrorActionPreference = "Stop"

. "$PSScriptRoot\..\build-common.ps1"
$Retail = Join-Path $MainTree "tmp\gamefiles"
$Layer = "$PSScriptRoot\..\layer\mods"
$Work = "$PSScriptRoot\out\model"
$ModelFolder = "graphics\objects\equipment\wristwatch"
$StrapMaterial = "$ModelFolder\wristwatch_strap.xbm"
$StrapSource = "$Retail\worlds\worlds\graphics\_materials\fchappart-m-2008043058529099.xbm"
$Rig = "graphics/characters/_common/pelvis_ref.skeleton"
# The first-person arm sets, by name and game path; Warren Clyde's is the one the watch is fitted to.
$Arms = [ordered]@{
    'Andre' = 'graphics/actors/buddy_andrehyppolite/andrehyppolite_avatar.xbg'
    'Frank' = 'graphics/actors/buddy_frankbilders/frankbilders_avatar.xbg'
    'Hakim' = 'graphics/actors/buddy_hakimechebbi/hakimechebbi_avatar.xbg'
    'Josip' = 'graphics/actors/buddy_josipidromeno/josipidromeno_avatar.xbg'
    'Marty' = 'graphics/actors/buddy_martyalencar/martyalencar_avatar.xbg'
    'Paul' = 'graphics/actors/buddy_paulferenc/paulferenc_avatar.xbg'
    'Quarbani' = 'graphics/actors/buddy_quarbani/quarbani_avatar.xbg'
    'Warren Clyde' = 'graphics/actors/buddy_warrenclyde/warrenclyde_avatar.xbg'
    'Xianyong' = 'graphics/actors/buddy_xianyongbai/xianyongbai_avatar.xbg'
    'Warren (characters)' = 'graphics/characters/buddies/warren/warren_avatar.xbg'
}
# The libraries the watch is added to: each world's, and the test range's, which DevTools builds from tmpla's.
$Libraries = [ordered]@{
    'world1' = "$Retail\worlds\worlds\worlds\world1\generated\entitylibrary.fcb"
    'world2' = "$Retail\worlds\worlds\worlds\world2\generated\entitylibrary.fcb"
    'testrange' = "$Retail\patch\worlds\tmpla\generated\entitylibrary.fcb"
}

$Show = "^(strap|fit|.*dial centre)"

if (Test-Path $Work) { Remove-Item -Recurse -Force $Work }
New-Item -ItemType Directory -Force "$Work\arms" | Out-Null
$built = @("$Layer\$ModelFolder") + ($Libraries.Keys | ForEach-Object {
    "$Layer\worlds\$_\generated\entitylibrary.fcb\Wristwatch" })
foreach ($dir in $built) {
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
}

# The stock watch, Reuben's and every arm set, with the skeleton the characters share.
Exec $Cli fc2model export -g $Game graphics/objects/equipment/watch/watch.xbg -o "$Work\watch.fc2model" | Out-Null
Exec $Cli fc2model export -g $Game graphics/actors/principal_reubenoluwagembi/reubenoluwagembi.xbg `
    --rig $Rig --no-actor -o "$Work\arms\reuben.fc2model" | Out-Null
$armPacks = @()
foreach ($name in $Arms.Keys) {
    $pack = "$Work\arms\$($name -replace '[^A-Za-z]', '').fc2model"
    Exec $Cli fc2model export -g $Game $Arms[$name] --rig $Rig --no-actor -o $pack | Out-Null
    $armPacks += "$name=$pack"
}
$warren = "$Work\arms\WarrenClyde.fc2model"

# The strap's fit on Warren Clyde's wrist, pushed out by the clearance.json that clearance.py measured on the fit
# without the push; then the model: the stock watch with the strap's material added and the strap added as a part.
Invoke-Blender "$PSScriptRoot\strap.py" "$Work\strap.json" ("$Work\watch.fc2model", $warren, "$Work\arms\reuben.fc2model",
    "$Work\strap.json", "$PSScriptRoot\clearance.json") $Show
Exec $Cli fc2model add-material "$Work\watch.fc2model" $StrapMaterial --from $StrapSource --name WRISTWATCH_STRAP | Out-Null
Exec python "$PSScriptRoot\model.py" "$Work\watch.fc2model" "$Work\strap.json" $StrapMaterial "$Work\wristwatch.fc2model" `
    "$Work\places.json"
Exec $Cli fc2model extract "$Work\wristwatch.fc2model" -o "$Work\extract" --all | Out-Null
New-Item -ItemType Directory -Force "$Layer\$ModelFolder" | Out-Null
foreach ($file in "wristwatch.xbg", "wristwatch_ref.skeleton", "wristwatch_strap.xbm") {
    Copy-Item "$Work\extract\mods\$ModelFolder\$file" "$Layer\$ModelFolder\$file"
}

# Where the watch sits on the arm, how each arm takes it, and the header the plugin reads both from.
Exec python "$PSScriptRoot\mount.py" $warren "$Work\wristwatch.fc2model" "$Work\strap.json" "$PSScriptRoot\mount.json"
Invoke-Blender "$PSScriptRoot\fit.py" "$PSScriptRoot\fit.md" ("$Work\strap.json", "$PSScriptRoot\clearance.json",
    "$PSScriptRoot\clearance-after.json", "$Work\fit.json", "$PSScriptRoot\fit.md", "$PSScriptRoot\seats.json" + $armPacks) $Show
Exec python "$PSScriptRoot\fit_header.py" "$PSScriptRoot\mount.json" "$PSScriptRoot\seats.json" "$PSScriptRoot\strap_shift.json" "$PSScriptRoot\..\src\fit.h" `
    @($Arms.Keys | ForEach-Object { "$_=$($Arms[$_])" })

# The archetype in each library.
foreach ($world in $Libraries.Keys) {
    Exec $Cli fcb decode $Libraries[$world] -o "$Work\$world.entitylibrary.xml" | Out-Null
    Exec python "$PSScriptRoot\archetype.py" "$Work\$world.entitylibrary.xml" "$Work\places.json" $Layer $world
}

# Check renders of what was built: exported back from the model the layer holds, on three arms. The
# extracted folder carries the files the model draws with, which the layer's does not.
if ($Renders) {
    New-Item -ItemType Directory -Force $Renders | Out-Null
    $roundTrip = "$Work\extract\mods\$ModelFolder\wristwatch.xbg"
    if ((Get-FileHash $roundTrip).Hash -ne (Get-FileHash "$Layer\$ModelFolder\wristwatch.xbg").Hash) {
        throw "the layer's model is not the extracted one"
    }
    Exec $Cli fc2model export $roundTrip -g $Game -o "$Work\built.fc2model" | Out-Null
    Exec python "$PSScriptRoot\roundtrip.py" "$Work\built.fc2model" "$Work\arms\reuben.fc2model" "$Work\roundtrip.fc2model"
    $shown = $armPacks | Where-Object { $_ -match '^(Warren Clyde|Quarbani|Marty)=' }
    Invoke-Blender "$PSScriptRoot\render.py" "$Renders\render.log" ("$Work\roundtrip.fc2model", "$PSScriptRoot\mount.json",
        "$Work\strap.json", $Renders + $shown) $Show
}
