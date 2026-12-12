# Pair the supplied reference images on the left with fresh DX12 captures
# on the right. Keep the original framing by padding any aspect mismatch.
[CmdletBinding()]
param([string]$Source, [string]$Gallery, [string]$Output)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$Source) { $Source = "$PSScriptRoot\..\..\t3-botw-survivors" }
if (!$Gallery) { $Gallery = "$PSScriptRoot\..\docs\screenshots" }
if (!$Output) { $Output = "$PSScriptRoot\..\docs\comparisons" }
$tool = (Get-Command ffmpeg.exe -CommandType Application | Select-Object -First 1).Source
$scenes = [ordered]@{
    'title' = 'hero-ruins'
    'meadow-awakening' = 'meadow-awakening'
    'shrine-stalker' = 'shrine-stalker'
    'relic-surge' = 'relic-surge'
    'ancient-warden' = 'ancient-warden'
    'hero-studio' = 'hero-studio'
    'portrait' = 'mobile-touch'
}
[IO.Directory]::CreateDirectory($Output) | Out-Null
$fit = 'scale=960:540:flags=lanczos:force_original_aspect_ratio=decrease,pad=960:540:(ow-iw)/2:(oh-ih)/2,setsar=1,format=rgb24'
foreach ($name in $scenes.Keys) {
    if ($name -eq 'portrait') {
        if (!(Test-Path -LiteralPath (Join-Path $Gallery 'portrait.png'))) { continue }
        $fit = 'scale=494:878:flags=lanczos:force_original_aspect_ratio=decrease,pad=494:878:(ow-iw)/2:(oh-ih)/2,setsar=1,format=rgb24'
    }
    $left = Join-Path $Source ('docs\screenshots\' + $scenes[$name] + '.jpg')
    $right = Join-Path $Gallery "$name.png"
    $result = Join-Path $Output "$name.png"
    & $tool -nostdin -hide_banner -loglevel error -y -threads 1 -i $left -threads 1 -i $right -filter_complex_threads 2 -filter_complex "[0:v]$fit[a];[1:v]$fit[b];[a][b]hstack=inputs=2" -threads 2 -frames:v 1 -update 1 $result
    if ($LASTEXITCODE) { throw "Comparison failed on $name" }
    Write-Output $result
}
