# Reproduce the gallery directly from the shipped executable. No desktop
# screenshots, external art, overlays or display capture utilities required.
[CmdletBinding()]
param(
    [string]$Executable, [string]$Output,
    [ValidateRange(640,7680)][int]$Width=1920,
    [ValidateRange(360,4320)][int]$Height=1080,
    [switch]$KeyScenesOnly
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$Executable) { $Executable = "$PSScriptRoot\..\dist\Wildsong\Wildsong.exe" }
if (!$Output) { $Output = "$PSScriptRoot\..\docs\screenshots" }
$exe = (Resolve-Path -LiteralPath $Executable).ProviderPath
$dir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
[IO.Directory]::CreateDirectory($dir) | Out-Null
function Save-WildsongFrame([string]$Scene, [string]$File, [string]$Flags='', [int]$W=$Width, [int]$H=$Height) {
    $png = Join-Path $dir "$File.png"
    $arg = "--scene $Scene --quality 2 --width $W --height $H --capture ""$png"" $Flags"
    $game = Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList $arg -PassThru
    try {
        if (!$game.WaitForExit(90000)) { throw "Timeout for $Scene, PID $($game.Id)" }
        if ($game.ExitCode -or !(Test-Path -LiteralPath $png)) {
            Get-Content -LiteralPath "$dir\last-run.log" -Tail 10
            throw "Could not capture $Scene, exit $($game.ExitCode)"
        }
        Write-Output "Captured $File at $W x $H"
    } finally { $game.Dispose() }
}
Save-WildsongFrame title title
Save-WildsongFrame meadow meadow-awakening
Save-WildsongFrame shrine shrine-stalker
Save-WildsongFrame swarm relic-surge
Save-WildsongFrame warden ancient-warden
Save-WildsongFrame studio hero-studio
if (!$KeyScenesOnly) {
    Save-WildsongFrame meadow portrait '--frames 23' 720 1280
    Save-WildsongFrame studio aelion '--lens 0 --clean'
    Save-WildsongFrame draft relic-choice
    Save-WildsongFrame blessings shrine-of-blessings
    Save-WildsongFrame codex relic-codex
    Save-WildsongFrame journey laser-lock '--seek 6619 --frames 50'
    Save-WildsongFrame summary victory
    Save-WildsongFrame journal journey-record
    Save-WildsongFrame journey endless-wilds '--seek 19889 --frames 60 --continue'
}
