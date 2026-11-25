<#
.SYNOPSIS
    Sets up the session's game copy for a mod performance test, switches it between the two states,
    collects DevTools' session logs, and puts the copy back.

.DESCRIPTION
    The copy is the one bound to this Claude session (scripts\fc2instance.py path), or FC2_GAME.

    reset    backs up the patch, bin\plugins and fcse.ini, deploys DevTools and UFCP (and -With) alone,
             removes every other plugin except DevTools.dll, and sets UFCP's Maximum frame rate to
             Unlocked, so frame time and CPU show a cost a cap would hide. Starts a run folder under
             "C:\Games\fc2instances\perftest\<copy>", outside the copy so cleaning it keeps the runs.
             -Length is one session's play in seconds, which compare.py scales its blocks to.
    mod      deploys the same plus the run's -Mod. In a sweep, -Mod names this state's mods instead and
             the state is named after them, a+b; -Drop leaves a base mod out, as the state without-<it>.
    switch   puts a state deployed earlier back by copying it: -State baseline or mod.
    collect  moves the session logs written since the current state was deployed into the run folder,
             as <state>-<n>.csv with their .phases.json, and says how much play each holds.
    restore  puts back the patch, bin\plugins and fcse.ini from before the reset.

    Each step but reset works on the newest run folder unless -Run names one. Builds are not done
    here: every layer named must be current already. Reset refuses while the newest run is not
    restored, since it would back up that run's test setup as the user's own; -Force backs it up anyway.
#>
param(
    [Parameter(Mandatory)][ValidateSet('reset', 'mod', 'switch', 'collect', 'restore')][string]$Step,
    [string[]]$Mod,
    [string[]]$With = @(),
    [string[]]$Drop = @(),
    [int]$Length = 30,
    [ValidateSet('baseline', 'mod')][string]$State,
    [string]$Run,
    [switch]$Force
)
$ErrorActionPreference = 'Stop'
# powershell -File hands "a,b" over as one string.
$Mod, $With, $Drop = foreach ($list in $Mod, $With, $Drop) { , @($list | ForEach-Object { $_ -split ',' } | Where-Object { $_ }) }

$Repo = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$Game = python "$Repo\scripts\fc2instance.py" path
if ($LASTEXITCODE -ne 0) { throw 'No game copy is bound to this session: claim one first, as the perftest skill says.' }
$Bin = "$Game\bin"
$Plugins = "$Bin\plugins"
$Data = "$Game\Data_Win32"
$Root = "C:\Games\fc2instances\perftest\$(Split-Path $Game -Leaf)"
$Base = @('DevTools', 'UFCP')

# The CLI reports progress on stderr, which Windows PowerShell would otherwise stop the script on.
function Invoke-Cli {
    $cli = Get-ChildItem "$Repo\tools\JackAll\src\JackAll.Cli\bin\*\net10.0\jackall-cli.exe" |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $cli) { throw 'jackall-cli is not built: dotnet build tools\JackAll\src\JackAll.Cli -c Release' }
    $ErrorActionPreference = 'Continue'
    & $cli.FullName @args 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw "jackall-cli $($args[0]) $($args[1]) failed" }
}

function Assert-GameClosed {
    if (Get-Process farcry2, FCSE -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$Bin\*" }) {
        throw 'The game is running in this copy: quit it first.'
    }
}

function Read-RunInfo($folder) { Get-Content "$folder\run.json" -Raw | ConvertFrom-Json }
function Save-RunInfo($folder, $info) { $info | ConvertTo-Json | Set-Content "$folder\run.json" -Encoding utf8 }

function Find-Run {
    if ($Run) { return (Resolve-Path $Run).Path }
    $newest = Get-ChildItem $Root -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending |
        Select-Object -First 1
    if (-not $newest) { throw "No run folder under $Root - start with -Step reset." }
    $newest.FullName
}

function Get-IniValue($section, $key) {
    # A copy never launched has no fcse.ini: every setting is at its default.
    if (-not (Test-Path "$Bin\fcse.ini")) { return '(default: no fcse.ini yet)' }
    $inSection = $false
    foreach ($line in [IO.File]::ReadAllLines("$Bin\fcse.ini")) {
        if ($line -match '^\[(.+)\]$') { $inSection = $Matches[1] -eq $section; continue }
        if ($inSection -and $line -match "^$([regex]::Escape($key))\s*=\s*(.*)$") { return $Matches[1] }
    }
    $null
}

function Set-IniValue($section, $key, $value) {
    $ini = "$Bin\fcse.ini"
    $lines = [Collections.Generic.List[string]]@(if (Test-Path $ini) { [IO.File]::ReadAllLines($ini) })
    $start = $lines.IndexOf("[$section]")
    if ($start -lt 0) {
        $lines.Add("[$section]")
        $start = $lines.Count - 1
    }
    $end = $start + 1
    while ($end -lt $lines.Count -and $lines[$end] -notmatch '^\[') { $end++ }
    for ($i = $start + 1; $i -lt $end; $i++) {
        if ($lines[$i] -match "^$([regex]::Escape($key))\s*=") { $lines.RemoveAt($i); $end--; break }
    }
    while ($end -gt $start + 1 -and $lines[$end - 1] -match '^\s*$') { $end-- }
    $lines.Insert($end, "$key = $value")
    [IO.File]::WriteAllLines($ini, $lines)
}

function Copy-Install($to) {
    New-Item -ItemType Directory -Force -Path $to | Out-Null
    Copy-Item "$Data\patch.fat", "$Data\patch.dat" $to
    Copy-Item $Plugins "$to\plugins" -Recurse
    if (Test-Path "$Bin\fcse.ini") { Copy-Item "$Bin\fcse.ini" $to }
}

function Restore-Install($from) {
    Copy-Item "$from\patch.fat", "$from\patch.dat" $Data
    Get-ChildItem $Plugins -Force | Remove-Item -Recurse -Force
    Copy-Item "$from\plugins\*" $Plugins -Recurse -Force
    # A copy never launched before the reset had no fcse.ini.
    if (Test-Path "$from\fcse.ini") { Copy-Item "$from\fcse.ini" $Bin -Force } else { Remove-Item "$Bin\fcse.ini" -ErrorAction SilentlyContinue }
}

function Deploy($folder, $info, $name, [string[]]$mods) {
    # A mod with no layer\ is a plain plugin: its built DLL is copied in by hand.
    $layers = @()
    $dlls = @()
    foreach ($m in $mods) {
        $path = "$Repo\mods\$m\layer"
        if (Test-Path $path) { $layers += '--layer', $path; continue }
        $dll = @(Get-ChildItem "$Repo\mods\$m\out\build\x86-release\*.dll")
        if ($dll.Count -ne 1) { throw "mods\$m has no layer\ and no single built DLL - build it first." }
        $dlls += $dll[0]
    }
    Invoke-Cli mod build --game $Game @layers | Select-Object -Last 3

    # Whatever no layer deployed, other than DevTools.dll, is not part of the test; the backup holds it.
    # jackall-cli writes no manifest when no layer carries a plugin.
    $keep = @('DevTools.dll', '.jackall-plugins.json')
    $manifest = "$Plugins\.jackall-plugins.json"
    if (Test-Path $manifest) { $keep += @((Get-Content $manifest -Raw | ConvertFrom-Json).files.path) }
    foreach ($file in Get-ChildItem $Plugins -Recurse -File -Force) {
        if ($keep -notcontains $file.FullName.Substring($Plugins.Length + 1)) { Remove-Item $file.FullName -Force }
    }
    Get-ChildItem $Plugins -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending |
        Where-Object { -not (Get-ChildItem $_.FullName -Force) } | Remove-Item
    foreach ($dll in $dlls) { Copy-Item $dll.FullName $Plugins -Force }

    # Only the two states switch can bring back are kept: a sweep's states would take 150 MB each.
    if ($name -in 'baseline', 'mod') { Copy-Install "$folder\state-$name" }
    $info.current = $name
    $info.deployed | Add-Member -NotePropertyName $name -NotePropertyValue (Get-Date).ToString('o') -Force
    Save-RunInfo $folder $info
    "deployed $name : layers $($mods -join ', ')"
    'plugins: ' + ((Get-ChildItem $Plugins -Recurse -File -Filter *.dll | ForEach-Object Name) -join ', ')
}

# What would keep frame time from showing a cost.
function Show-Settings {
    'UFCP Maximum frame rate: ' + (Get-IniValue 'UFCP' 'Maximum frame rate')
    $gamer = "$([Environment]::GetFolderPath('MyDocuments'))\My Games\Far Cry 2\GamerProfile.xml"
    if ((Get-Content $gamer -Raw) -match '<RenderProfile[^>]*\sVSync="(\d)"') {
        "VSync: $($Matches[1])" + $(if ($Matches[1] -ne '0') { '  <- caps the frame rate at the refresh rate: turn it off in the game options' })
    }
}

switch ($Step) {
    'reset' {
        if (-not $Mod) { throw '-Mod names the mod to test, as its folder under mods\.' }
        Assert-GameClosed
        if (-not (Test-Path "$Bin\FCSE.exe")) { throw "FCSE.exe is not in $Bin - install FCSE first." }
        $dll = "$Repo\mods\DevTools\out\build\x86-release\DevTools.dll"
        if (-not (Test-Path $dll)) { throw 'DevTools is not built: mods\DevTools\build.ps1' }
        $last = Get-ChildItem $Root -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending |
            Select-Object -First 1
        if ($last -and -not $Force -and -not (Read-RunInfo $last.FullName).restored) {
            throw "The last run, $($last.FullName), was never restored: -Step restore puts the copy back first, or -Force backs up the copy as it is."
        }

        $folder = Join-Path $Root ((Get-Date).ToString('yyyy-MM-dd-HHmm') + "-$($Mod -join '+')")
        # A stock copy has no plugins folder yet.
        New-Item -ItemType Directory -Force -Path $Plugins | Out-Null
        Copy-Install "$folder\before"
        $info = [pscustomobject]@{
            mod = $Mod -join '+'; with = $With; length = $Length; current = $null; deployed = [pscustomobject]@{}
            restored = $false
        }
        Save-RunInfo $folder $info
        "backed up to $folder\before"

        Copy-Item $dll "$Plugins\DevTools.dll" -Force
        Set-IniValue 'UFCP' 'Maximum frame rate' 'Unlocked'
        Deploy $folder $info 'baseline' ($Base + $With)
        Show-Settings
        "run folder: $folder"
    }
    'mod' {
        Assert-GameClosed
        $folder = Find-Run
        $info = Read-RunInfo $folder
        $with = @($info.with | Where-Object { $_ })
        if ($Drop) {
            Deploy $folder $info "without-$($Drop -join '+')" (@($Base | Where-Object { $_ -notin $Drop }) + $with)
        } elseif ($Mod) {
            Deploy $folder $info ($Mod -join '+') ($Base + $with + $Mod)
        } else {
            Deploy $folder $info 'mod' ($Base + $with + $info.mod)
        }
        Show-Settings
    }
    'switch' {
        if (-not $State) { throw '-State baseline or mod.' }
        Assert-GameClosed
        $folder = Find-Run
        $info = Read-RunInfo $folder
        if (-not (Test-Path "$folder\state-$State")) { throw "state $State was never deployed in this run." }
        Restore-Install "$folder\state-$State"
        $info.current = $State
        $info.deployed | Add-Member -NotePropertyName $State -NotePropertyValue (Get-Date).ToString('o') -Force
        Save-RunInfo $folder $info
        "switched to $State"
    }
    'collect' {
        $folder = Find-Run
        $info = Read-RunInfo $folder
        $since = [datetime]$info.deployed.($info.current)
        $logs = Get-ChildItem "$Bin\DevTools-session-*.csv" -ErrorAction SilentlyContinue |
            Where-Object { $_.CreationTime -gt $since } | Sort-Object CreationTime
        if (-not $logs) { "no session log since $($info.current) was deployed at $since" }
        foreach ($log in $logs) {
            $n = 1
            while (Test-Path "$folder\$($info.current)-$n.csv") { $n++ }
            $to = "$folder\$($info.current)-$n.csv"
            Move-Item $log.FullName $to
            $phases = [IO.Path]::ChangeExtension($log.FullName, '.phases.json')
            if (Test-Path $phases) { Move-Item $phases ([IO.Path]::ChangeExtension($to, '.phases.json')) }
            $play = 0.0; $frames = 0
            foreach ($line in [IO.File]::ReadLines($to)) {
                $cells = $line.Split(',')
                if ($cells.Count -gt 3 -and $cells[3] -eq '1') { $play += [double]$cells[1]; $frames++ }
            }
            $line = '{0}: {1:N0} s in play, {2:N0} frames' -f (Split-Path $to -Leaf), ($play / 1000), $frames
            if ($play / 1000 -lt 0.75 * $info.length) { $line += "  <- short: this run was given $($info.length) s" }
            $line
        }
    }
    'restore' {
        Assert-GameClosed
        $folder = Find-Run
        $info = Read-RunInfo $folder
        Restore-Install "$folder\before"
        $info.restored = $true
        Save-RunInfo $folder $info
        "restored the copy from $folder\before"
    }
}
