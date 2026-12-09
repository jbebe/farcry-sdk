# What the build scripts share, dot-sourced: the repository, the main tree, JackAll's CLI, Exec and Invoke-Blender.
$Repo = Resolve-Path "$PSScriptRoot\..\.."
# The gitignored tmp\ and the built JackAll are in the main working tree, also when this runs from a worktree.
$MainTree = Split-Path -Parent (git -C $Repo rev-parse --path-format=absolute --git-common-dir)
$CliPath = "tools\JackAll\src\JackAll.Cli\bin\Release\net10.0\jackall-cli.exe"
$Cli = @($Repo, $MainTree | ForEach-Object { Join-Path $_ $CliPath } | Where-Object { Test-Path $_ })[0]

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

# Runs a Blender script (its full path), which exits 0 when it fails, so only a Traceback in its log in $Work
# and the file it writes last tell. Returns the log's lines that match the pattern.
function Invoke-Blender([string]$script, [string]$expected, [string[]]$arguments, [string]$show) {
    if (Test-Path $expected) { Remove-Item $expected }
    $log = "$Work\$([IO.Path]::GetFileNameWithoutExtension($script)).log"
    Exec $Blender --factory-startup -b --python $script '--' @arguments | Out-File $log -Encoding utf8
    if ((Select-String -Path $log -Pattern "Traceback" -Quiet) -or -not (Test-Path $expected)) {
        throw "$(Split-Path -Leaf $script) failed, see $log"
    }
    Get-Content $log | Select-String $show | ForEach-Object { $_.Line }
}
