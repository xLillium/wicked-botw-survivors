# Record actual game frames and frame-synchronous procedural stereo.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Destination,
    [string]$Executable,
    [ValidatePattern('^[a-zA-Z0-9-]+$')][string]$Scene = 'title',
    [ValidateRange(1,30000)][int]$Frames = 300,
    [ValidateRange(0,30000)][int]$Skip = 0,
    [ValidateRange(0,60000)][int]$Seek = 0,
    [ValidateRange(0,600)][int]$Dwell = 0,
    [switch]$ContinueEndless,
    [ValidateRange(360,7680)][int]$Width = 1920,
    [ValidateRange(320,4320)][int]$Height = 1080,
    [ValidateRange(0,2)][int]$Quality = 2,
    [ValidateRange(0,6)][int]$Lens = 3,
    [ValidateRange(0,12)][int]$Clip = 0,
    [double]$Yaw = 0, [double]$Zoom = 1, [double]$Tilt = 0,
    [ValidateRange(0,32)][int]$Crf = 16,
    [switch]$Clean
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$Executable) { $Executable = "$PSScriptRoot\..\build\Release\Wildsong.exe" }
if ($Width%2 -or $Height%2) { throw 'Use even dimensions for H.264.' }
$path = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
$dir = [IO.Path]::GetDirectoryName($path)
$ext = [IO.Path]::GetExtension($path)
if ($ext -notin @('.mp4','.mkv')) { throw 'Use .mp4 for playback or .mkv for lossless audio.' }
$game = (Resolve-Path -LiteralPath $Executable).ProviderPath
$encoder = (Get-Command ffmpeg.exe -CommandType Application | Select-Object -First 1).Source
[IO.Directory]::CreateDirectory($dir) | Out-Null
$prefix = Join-Path $dir ([guid]::NewGuid().ToString('N'))
$track = "$prefix.wav"
$temp = "$prefix.mkv"
function New-HiddenProcess([string]$Program,[string]$Parameters) {
    $proc = [Diagnostics.Process]::new()
    $proc.StartInfo = [Diagnostics.ProcessStartInfo]::new($Program,$Parameters)
    $proc.StartInfo.UseShellExecute = $false
    $proc.StartInfo.CreateNoWindow = $true
    $proc.StartInfo.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
    return $proc
}
$flags = "--scene $Scene --record ""$track"" --width $Width --height $Height --quality $Quality --frames $Frames --skip $Skip --lens $Lens --clip $Clip --yaw $Yaw --tilt $Tilt --zoom $Zoom"
$flags += " --seek $Seek --dwell $Dwell"
if ($ContinueEndless) { $flags += ' --continue' }
if ($Clean) { $flags += ' --clean' }
$player = New-HiddenProcess $game $flags
$player.StartInfo.RedirectStandardOutput = $true
$common = '-hide_banner -loglevel error -nostdin -y -threads 1 -filter_threads 1'
$codec = "-c:v libx264 -preset fast -threads 3 -crf $Crf -vf scale=out_color_matrix=bt709:out_range=tv,format=yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709"
$writer = New-HiddenProcess $encoder "$common -f rawvideo -video_size $($Width)x$Height -pixel_format rgba -framerate 60 -i pipe:0 -an $codec ""$temp"""
$writer.StartInfo.RedirectStandardInput = $true
try {
    [void]$writer.Start()
    try {
        [void]$player.Start()
        try {
            $player.StandardOutput.BaseStream.CopyTo($writer.StandardInput.BaseStream,1048576)
        } finally {
            $player.StandardOutput.Close()
            $player.WaitForExit()
        }
    } finally {
        $writer.StandardInput.Close()
        $writer.WaitForExit()
    }
    if ($player.ExitCode -or $writer.ExitCode) {
        Get-Content -LiteralPath (Join-Path $dir 'last-run.log') -Tail 10
        throw "Recording failed. Game $($player.ExitCode), encoder $($writer.ExitCode)."
    }
    if ((Get-Item -LiteralPath $track).Length -ne (44 + 3200*$Frames)) {
        throw 'Unexpected audio duration.'
    }
    $audio = if ($ext -eq '.mp4') { '-c:a aac -b:a 256k -movflags +faststart' } else { '-c:a copy' }
    $mux = New-HiddenProcess $encoder "$common -i ""$temp"" -i ""$track"" -map 0:v -map 1:a -c:v copy $audio ""$path"""
    try {
        [void]$mux.Start()
        $mux.WaitForExit()
        if ($mux.ExitCode) { throw 'Failed to join the audio track and video.' }
    } finally { $mux.Dispose() }
    Write-Output "Recorded $Frames frames of $Scene at $($Width)x$Height, 60 fps, 48 kHz stereo."
    Write-Output $path
} finally {
    $player.Dispose()
    $writer.Dispose()
    foreach ($item in @($temp,$track)) {
        if ([IO.File]::Exists($item)) { Remove-Item -LiteralPath $item }
    }
}
