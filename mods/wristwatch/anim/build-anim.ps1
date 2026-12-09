<#
.SYNOPSIS
    Builds the eight watch banks for a watch worn on the inside of the left wrist into the layer.

.DESCRIPTION
    The scripts beside this one do the work, each saying what it makes. Reads the stock watch, its banks
    and Warren Clyde's arms from the install, and the worn watch from the layer; writes the banks under
    their stock names into layer\mods: the left arm brings the worn watch to the stock watch's place, the
    right thumb and index tips move from the stock bezel onto the worn one's rim, the rest of the right arm
    stays stock. With -Renders it also writes review renders and contact sheets there.
#>
param(
    [string]$Game = 'C:\Games\Far Cry 2',
    [string]$Blender = 'C:\Programs\Blender 5.2\blender.exe',
    [string]$Renders
)
$ErrorActionPreference = "Stop"

. "$PSScriptRoot\..\build-common.ps1"
$Layer = "$PSScriptRoot\..\layer\mods"
$Work = "$PSScriptRoot\out"
$Folder = "graphics\characters\_common\animations\equipment\equipped_gadget\watch"
$Prefix = "1stge_uppb_"
$Banks = "draw_+000fw_watch_i1", "draw_+000fw_watchbedroll_i1", "holster_+000fw_watch_i1", "idle_+000fw_watch_i1",
    "rotate_+000fw_watchbedroll_i1", "transitionccw_+000fw_watch_i1", "transitioncw_+000fw_watch_i1",
    "agree_+000fw_watchbedroll_i1"
$Rig = "graphics/characters/_common/pelvis_ref.skeleton"

$Show = "^(hold|wrist|draw|holster|idle|rotate|transition|agree|stock run|wrote)"

if (Test-Path $Work) { Remove-Item -Recurse -Force $Work }
New-Item -ItemType Directory -Force $Work | Out-Null
$clips = $Banks | ForEach-Object { "--clip"; "$($Folder -replace '\\','/')/$Prefix$_.mab" }
Exec $Cli fc2model export -g $Game graphics/objects/equipment/watch/watch.xbg @clips -o "$Work\stock.fc2model" | Out-Null
Exec $Cli fc2model export -g $Game graphics/actors/buddy_warrenclyde/warrenclyde_avatar.xbg --rig $Rig --no-actor @clips `
    -o "$Work\avatar.fc2model" | Out-Null
# The worn watch: the model's own round trip when the model was built here, which carries its textures,
# else the layer's model, which draws untextured but is the same geometry.
$Worn = "$PSScriptRoot\..\model\out\model\roundtrip.fc2model"
if (-not (Test-Path $Worn)) {
    $Worn = "$Work\worn.fc2model"
    Exec $Cli fc2model export -g $Game "$Layer\graphics\objects\equipment\wristwatch\wristwatch.xbg" -o $Worn | Out-Null
}

# The banks, in a copy of Warren's pack, and the same banks as the layer's files.
Invoke-Blender "$PSScriptRoot\bake.py" "$Work\arms.fc2model" ("$Work\avatar.fc2model", "$Work\stock.fc2model", $Worn,
    "$Work\arms.fc2model", "$Work\bake.json") $Show
Exec $Cli fc2model extract "$Work\arms.fc2model" -o "$Work\extract" --all | Out-Null
New-Item -ItemType Directory -Force "$Layer\$Folder" | Out-Null
foreach ($bank in $Banks) {
    $found = Get-ChildItem -Recurse "$Work\extract" -Filter "$Prefix$bank.mab" | Select-Object -First 1
    if (-not $found) { throw "$bank was not extracted" }
    Copy-Item $found.FullName "$Layer\$Folder\$Prefix$bank.mab"
}

if ($Renders) {
    New-Item -ItemType Directory -Force $Renders | Out-Null
    Invoke-Blender "$PSScriptRoot\review.py" "$Renders\review.json" ("$Work\arms.fc2model", "$Work\stock.fc2model", $Worn, $Renders) $Show
    Exec python "$PSScriptRoot\sheets.py" $Renders
}
