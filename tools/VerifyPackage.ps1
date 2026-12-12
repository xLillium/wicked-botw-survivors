# Test the shipping archive in a fresh directory, outside the build tree.
[CmdletBinding()]
param(
    [string]$Archive,
    [string]$Output,
    [switch]$WithoutAudioDevice
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$Archive) { $Archive = "$PSScriptRoot\..\dist\Wildsong-Windows-x64.zip" }
if (!$Output) { $Output = "$PSScriptRoot\..\artifacts" }
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$archivePath = (Resolve-Path -LiteralPath $Archive).ProviderPath
$hash = (Get-FileHash -LiteralPath $archivePath).Hash
if ($hash -ne ((Get-Content -LiteralPath "$archivePath.sha256" -Raw) -split ' ')[0]) {
    throw 'Archive hash mismatch'
}
$dir = Join-Path ([IO.Path]::GetFullPath($Output)) ("Portable test " + [char]0x00e9 + [char]0x5c71 + ' ' + [guid]::NewGuid().ToString('N').Substring(0,8))
$base = Join-Path $dir 'Wildsong'
$exe = Join-Path $base 'Wildsong.exe'
[IO.Compression.ZipFile]::ExtractToDirectory($archivePath, $dir)
Write-Output "Extracted $dir"
$listing = Get-Content -LiteralPath "$base\SHA256SUMS"
function Test-WildsongFiles {
    if (@(Get-ChildItem -LiteralPath $base -File -Recurse -Force).Count -ne ($listing.Count+1)) {
        throw 'Unexpected files in the game directory'
    }
    foreach ($line in $listing) {
        $parts = $line -split '  ',2
        if ((Get-FileHash -LiteralPath (Join-Path $base $parts[1])).Hash -ne $parts[0]) {
            throw "Hash mismatch for $($parts[1])"
        }
    }
}
Test-WildsongFiles
function Invoke-WildsongTest([string]$Name,[string]$Flags,[bool]$CheckModules) {
    $out = Join-Path $dir $Name
    [IO.Directory]::CreateDirectory($out) | Out-Null
    $picture = Join-Path $out 'Test output.png'
    $argsText = "--capture ""$picture"" --width 1280 --height 720 $Flags"
    if (!$WithoutAudioDevice) { $argsText += ' --audio-probe' }
    $p = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -ArgumentList $argsText -PassThru
    try {
        $loaded = @{}
        if ($CheckModules -and !$p.WaitForExit(2150)) {
            $p.Refresh()
            foreach ($m in $p.Modules) {
                if ($m.ModuleName -in @('msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll','dxcompiler.dll')) {
                    $loaded[$m.ModuleName] = $m.FileName
                    Write-Output "Loaded $($m.FileName)"
                }
            }
        }
        if (!$p.WaitForExit(60000)) { throw "Timeout for $Name, PID $($p.Id)" }
        $log = Get-Content -LiteralPath "$out\last-run.log" -Encoding UTF8 -Raw
        Write-Output $log
        if ($p.ExitCode -or $log -notmatch 'Clean shutdown' -or $log -notmatch 'DX12 on ') {
            throw "Game failed with exit code $($p.ExitCode)"
        }
        if (!$WithoutAudioDevice -and $log -notmatch 'XAudio2 completed [1-9]\d+ frames') {
            throw 'No sound frames reached the audio device'
        }
        if ($Name -eq 'Smoke' -and $log -notmatch 'Rehearsal passed') { throw 'Input rehearsal failed' }
        if ($CheckModules) {
            foreach ($nameKey in @('msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')) {
                if ($loaded[$nameKey] -ne "$base\$nameKey") { throw "Wrong DLL path for $nameKey" }
            }
            if ($loaded['dxcompiler.dll'] -and $loaded['dxcompiler.dll'] -ne "$base\dxcompiler.dll") {
                throw 'DXC came from outside the game folder'
            }
        }
        if (!(Test-Path -LiteralPath "$out\wicked.log")) { throw 'Missing runtime log' }
        $png = [Drawing.Image]::FromFile($picture)
        try {
            if ($png.Width -ne 1280 -or $png.Height -ne 720) { throw 'Unexpected capture dimensions' }
        } finally { $png.Dispose() }
    } finally { $p.Dispose() }
}
Invoke-WildsongTest 'Smoke' '--smoke' $false
Invoke-WildsongTest 'Field' '--scene crowd --pace 120 --frames 360' $true
Test-WildsongFiles
Write-Output "Verified $($listing.Count) files before and after launch, archive $hash"
