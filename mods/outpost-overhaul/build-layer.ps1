# Builds the brain part of layer\ from the installed game: the vehicle brain's patrol plan seats
# the passengers too, as a fragment JackAll merges into the player's own brain.
param(
    [string]$Game = 'C:\Games\Far Cry 2',
    [string]$Cli = "$PSScriptRoot\..\..\tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe"
)
$ErrorActionPreference = 'Stop'

# The CLI reports progress on stderr, which Windows PowerShell would otherwise stop the script on.
function Invoke-Cli {
    $ErrorActionPreference = 'Continue'
    & $Cli @args 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw "jackall-cli $($args[0]) $($args[1]) failed" }
}

$work = Join-Path ([IO.Path]::GetTempPath()) 'outpost-overhaul-brain'
$fragments = "$PSScriptRoot\layer\mods\scripts\game\newbrains\vehiclebrain.ai.rml"
foreach ($dir in $work, $fragments) { if (Test-Path $dir) { Remove-Item -Recurse -Force $dir } }

Invoke-Cli archive extract "$Game\Data_Win32\worlds\worlds.fat" --names --filter vehiclebrain.ai.rml -o $work
$brain = (Get-ChildItem -Recurse $work -Filter vehiclebrain.ai.rml).FullName
Invoke-Cli ai unpack $brain
$source = $brain -replace '\.ai\.rml$', '.source.xml'

$doc = New-Object Xml.XmlDocument
$doc.Load($source)

# The patrol plan's role priorities, driver 3, gunner 2, passenger 0: the passenger gets a seat too.
$patrol = @($doc.SelectNodes("/*/Task[@Name='::VehicleBrain/VehicleBrain/PatrolPlan/NeedDriver'][@Class='CTaskVehicleSetUserRolePriority'][Parameter[@Name='driverPriority'][@Value='3']][Parameter[@Name='gunnerPriority'][@Value='2']][Parameter[@Name='passengerPriority'][@Value='0']]"))
if ($patrol.Count -ne 1) { throw "expected the patrol plan's role-priority task at 3/2/0, found $($patrol.Count)" }
$patrol[0].SelectSingleNode("Parameter[@Name='passengerPriority']").SetAttribute('Value', '1')

$doc.Save($source)
Invoke-Cli ai fragments $source --base $brain --out $fragments
Remove-Item -Recurse -Force $work
