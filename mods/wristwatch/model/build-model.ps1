<#
.SYNOPSIS
    Builds the worn watch into the layer: its model, skeleton and strap material, its archetype, and the
    numbers that place it on the arm.

.DESCRIPTION
    The scripts beside this one do the work, each saying what it makes. Reads the game's models from the
    install and the retail library and material files from the extracted game under tmp\; writes
    layer\mods, mount.json and fit.md. With -Renders it also writes check renders of the built files.
#>
param(
    [string]$Game = 'C:\Games\Far Cry 2',
    [string]$Blender = 'C:\Programs\Blender 5.2\blender.exe',
    [string]$Renders
)
$ErrorActionPreference = "Stop"

# The gitignored tmp\ and the built JackAll are in the main working tree, also when this runs from a worktree.
$Repo = Resolve-Path "$PSScriptRoot\..\..\.."
$MainTree = Split-Path -Parent (git -C $Repo rev-parse --path-format=absolute --git-common-dir)
$Retail = Join-Path $MainTree "tmp\gamefiles"
$CliPath = "tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe"
$Cli = @($Repo, $MainTree | ForEach-Object { Join-Path $_ $CliPath } | Where-Object { Test-Path $_ })[0]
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

# Runs a program and returns its output, throwing when it fails. The CLI reports progress on stderr,
# which Windows PowerShell would otherwise stop the script on.
function Exec([string]$program) {
    $ErrorActionPreference = "Continue"
    $output = & $program @args 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) {
        $output | Select-Object -Last 20 | Write-Host
        throw "$(Split-Path -Leaf $program) $($args[0]) failed"
    }
    $output
}

# Runs a Blender script, which exits 0 when it fails, so only the file it writes last tells.
function Invoke-Blender([string]$script, [string]$expected, [string[]]$arguments) {
    if (Test-Path $expected) { Remove-Item $expected }
    $log = "$Work\$([IO.Path]::GetFileNameWithoutExtension($script)).log"
    Exec $Blender --factory-startup -b --python "$PSScriptRoot\$script" '--' @arguments | Out-File $log -Encoding utf8
    if (-not (Test-Path $expected)) { throw "$script failed, see $log" }
    Get-Content $log | Select-String "^(strap|fit|.*dial centre)" | ForEach-Object { $_.Line }
}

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
Invoke-Blender strap.py "$Work\strap.json" ("$Work\watch.fc2model", $warren, "$Work\arms\reuben.fc2model", "$Work\strap.json",
    "$PSScriptRoot\clearance.json")
Exec $Cli fc2model add-material "$Work\watch.fc2model" $StrapMaterial --from $StrapSource --name WRISTWATCH_STRAP | Out-Null
Exec python "$PSScriptRoot\model.py" "$Work\watch.fc2model" "$Work\strap.json" $StrapMaterial "$Work\wristwatch.fc2model" `
    "$Work\places.json"
Exec $Cli fc2model extract "$Work\wristwatch.fc2model" -o "$Work\extract" --all | Out-Null
New-Item -ItemType Directory -Force "$Layer\$ModelFolder" | Out-Null
foreach ($file in "wristwatch.xbg", "wristwatch_ref.skeleton", "wristwatch_strap.xbm") {
    Copy-Item "$Work\extract\mods\$ModelFolder\$file" "$Layer\$ModelFolder\$file"
}

# Where the watch sits on the arm, and how each arm takes it.
Exec python "$PSScriptRoot\mount.py" $warren "$Work\wristwatch.fc2model" "$Work\strap.json" "$PSScriptRoot\mount.json"
Invoke-Blender fit.py "$PSScriptRoot\fit.md" ("$Work\strap.json", "$PSScriptRoot\clearance.json", "$PSScriptRoot\clearance-after.json", "$Work\fit.json",
    "$PSScriptRoot\fit.md" + $armPacks)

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
    Invoke-Blender render.py "$Renders\render.log" ("$Work\roundtrip.fc2model", "$PSScriptRoot\mount.json",
        "$Work\strap.json", $Renders + $shown)
}
