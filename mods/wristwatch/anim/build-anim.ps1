<#
.SYNOPSIS
    Builds the eight watch banks for a watch worn on the left wrist into the layer.

.DESCRIPTION
    The scripts beside this one do the work, each saying what it makes. Reads the stock watch, its banks
    and Warren Clyde's arms from the install, and the worn watch from the layer; writes the banks under
    their stock names into layer\mods. Also writes out\idle_leftonly, the idle without the right arm,
    which is not part of the layer. With -Renders it also writes review renders and contact sheets there.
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
$CliPath = "tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe"
$Cli = @($Repo, $MainTree | ForEach-Object { Join-Path $_ $CliPath } | Where-Object { Test-Path $_ })[0]
$Layer = "$PSScriptRoot\..\layer\mods"
$Work = "$PSScriptRoot\out"
$Folder = "graphics\characters\_common\animations\equipment\equipped_gadget\watch"
$Prefix = "1stge_uppb_"
$Banks = "draw_+000fw_watch_i1", "draw_+000fw_watchbedroll_i1", "holster_+000fw_watch_i1", "idle_+000fw_watch_i1",
    "rotate_+000fw_watchbedroll_i1", "transitionccw_+000fw_watch_i1", "transitioncw_+000fw_watch_i1",
    "agree_+000fw_watchbedroll_i1"
$Rig = "graphics/characters/_common/pelvis_ref.skeleton"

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
    if ((Select-String -Path $log -Pattern "Traceback" -Quiet) -or -not (Test-Path $expected)) {
        throw "$script failed, see $log"
    }
    Get-Content $log | Select-String "^(hold|draw|holster|idle|rotate|transition|agree|dropped|twist|wrote)" |
        ForEach-Object { $_.Line }
}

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
Invoke-Blender bake.py "$Work\arms.fc2model" ("$Work\avatar.fc2model", "$Work\stock.fc2model", $Worn, "$Work\arms.fc2model", "$Work\bake.json")
Exec $Cli fc2model extract "$Work\arms.fc2model" -o "$Work\extract" --all | Out-Null
New-Item -ItemType Directory -Force "$Layer\$Folder" | Out-Null
foreach ($bank in $Banks) {
    $found = Get-ChildItem -Recurse "$Work\extract" -Filter "$Prefix$bank.mab" | Select-Object -First 1
    if (-not $found) { throw "$bank was not extracted" }
    Copy-Item $found.FullName "$Layer\$Folder\$Prefix$bank.mab"
}

# The idle without the right arm, for a later test of the layering.
$idle = "$($Folder -replace '\\','/')/${Prefix}idle_+000fw_watch_i1.mab"
New-Item -ItemType Directory -Force "$Work\idle_leftonly" | Out-Null
Invoke-Blender leftonly.py "$Work\idle_leftonly\arms.fc2model" ("$Work\arms.fc2model", "$Work\idle_leftonly\arms.fc2model", $idle)
Exec $Cli fc2model extract "$Work\idle_leftonly\arms.fc2model" -o "$Work\idle_leftonly\extract" --all | Out-Null
$found = Get-ChildItem -Recurse "$Work\idle_leftonly\extract" -Filter "${Prefix}idle_+000fw_watch_i1.mab" | Select-Object -First 1
Copy-Item $found.FullName "$Work\idle_leftonly\${Prefix}idle_+000fw_watch_i1.mab"

if ($Renders) {
    New-Item -ItemType Directory -Force $Renders | Out-Null
    Invoke-Blender review.py "$Renders\review.json" ("$Work\arms.fc2model", "$Work\stock.fc2model", $Worn, $Renders)
    Exec python "$PSScriptRoot\sheets.py" $Renders
}
