# A minute of live DX12 frames. Each cut uses the game's own score and
# effects, with short audio ramps at the edit points to remove clicks.
[CmdletBinding()]
param([string]$Executable, [string]$Output, [switch]$Reuse)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$Executable) { $Executable = "$PSScriptRoot\..\dist\Wildsong\Wildsong.exe" }
if (!$Output) { $Output = "$PSScriptRoot\..\dist\Wildsong-Highlights.mp4" }
$folder = [IO.Path]::GetFullPath("$PSScriptRoot\..\artifacts\film")
[IO.Directory]::CreateDirectory($folder) | Out-Null
$outPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($outPath)) | Out-Null
$ffmpeg = (Get-Command ffmpeg.exe -CommandType Application | Select-Object -First 1).Source
$cuts = @(
    @{Scene='title';   Frames=180; Skip=22}
    @{Scene='studio';  Frames=120; Skip=14; Lens=0; Clean=$true}
    @{Scene='studio';  Frames=180; Skip=26; Lens=3}
    @{Scene='studio';  Frames=120; Skip=10; Lens=4; Clip=7; Clean=$true}
    @{Scene='journey'; Frames=480; Skip=34; Dwell=100}
    @{Scene='meadow';  Frames=240; Skip=9; Dwell=60}
    @{Scene='shrine';  Frames=180; Skip=14; Dwell=78}
    @{Scene='journey'; Frames=300; Seek=6500; Skip=25; Dwell=45}
    @{Scene='journey'; Frames=240; Seek=14775; Skip=19; Dwell=60}
    @{Scene='swarm';   Frames=240; Skip=10; Dwell=49}
    @{Scene='warden';  Frames=240; Skip=8; Dwell=45}
    @{Scene='journey'; Frames=540; Seek=17914; Skip=25; Dwell=43}
    @{Scene='journey'; Frames=240; Seek=19838; Skip=18; Dwell=47; ContinueEndless=$true}
    @{Scene='studio';  Frames=120; Skip=11; Lens=4; Clip=11; Clean=$true}
    @{Scene='title';   Frames=180; Skip=153}
)
$list = @('ffconcat version 1.0')
$total = 0
for ($index=0; $index -lt $cuts.Count; $index++) {
    $cut = $cuts[$index]
    $id = '{0:d2}-{1}' -f ($index+1),$cut.Scene
    $raw = "$folder\$id-source.mkv"
    $piece = "$folder\$id.mkv"
    $total += $cut.Frames
    if (!$Reuse -or !(Test-Path -LiteralPath $raw -PathType Leaf)) {
        & "$PSScriptRoot\Record.ps1" -Executable $Executable -Destination $raw -Crf 17 @cut
    }
    $fadeOut = if ($index -eq $cuts.Count-1) { 33120 } else { 3600 }
    $end = $cut.Frames*800-$fadeOut
    $ramp = "afade=t=in:ss=0:ns=1728,afade=t=out:ss=$end"+":ns=$fadeOut"
    & $ffmpeg -hide_banner -loglevel error -nostdin -y -threads 1 -filter_threads 1 -i $raw -map 0:v -map 0:a -c:v copy -af $ramp -c:a pcm_s16le $piece
    if ($LASTEXITCODE) { throw "Audio cut failed for $id" }
    $list += "file '$id.mkv'"
    $list += "duration $($cut.Frames/60)"
}
if ($total -ne 3600) { throw "Unexpected length, $total frames" }
[IO.File]::WriteAllLines("$folder\cuts.txt", [string[]]$list, [Text.Encoding]::ASCII)
& $ffmpeg -nostdin -hide_banner -loglevel error -y -threads 1 -filter_threads 1 -f concat -safe 1 -i "$folder\cuts.txt" -map 0:v -map 0:a -c:v copy -af 'asetpts=N/SR/TB' -c:a aac -b:a 256k -movflags +faststart -metadata 'title=WILDSONG - Echoes of the Ruins' $outPath
if ($LASTEXITCODE) { throw 'Final film assembly failed' }
Write-Output $outPath
