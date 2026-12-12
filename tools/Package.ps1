# Package only files from the build graph, including for incremental builds.
[CmdletBinding()]
param(
    [string]$WickedRoot,
    [string]$Release,
    [string]$Output
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$WickedRoot) {
    $sdk = if ($env:WICKED_HOME) { $env:WICKED_HOME } else { Join-Path $env:USERPROFILE 'tools\WickedEngine' }
    $WickedRoot = Join-Path $sdk 'source'
}
if (!$Release) { $Release = "$PSScriptRoot\..\build\Release" }
if (!$Output) { $Output = "$PSScriptRoot\..\dist" }
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = [IO.Path]::GetFullPath("$PSScriptRoot\..")
$destination = [IO.Path]::GetFullPath($Output)
$base = Join-Path $destination 'Wildsong'
$archive = Join-Path $destination 'Wildsong-Windows-x64.zip'
if (!$env:VCToolsRedistDir) { throw 'Run package.bat with the x64 MSVC environment and redistributable installed.' }
$crt = Get-ChildItem -LiteralPath (Join-Path $env:VCToolsRedistDir 'x64') -Directory -Filter 'Microsoft.VC*.CRT' |
    Sort-Object Name -Descending | Select-Object -First 1
if (!$crt) { throw 'The x64 MSVC redistributable directory was not found.' }
$files = [ordered]@{}
foreach ($relative in Get-Content -LiteralPath "$Release\runtime-files.txt") {
    if (!$relative) { continue }
    if ($relative -notmatch '^(Wildsong\.exe|dxcompiler\.dll|shaders/(hlsl6|wild)/[a-zA-Z0-9_]+\.cso|assets/[a-zA-Z0-9_]+\.(png|wsrig))$') {
        throw "Unexpected runtime path $relative"
    }
    $files[$relative] = Join-Path $Release $relative
}
foreach ($dll in @('msvcp140.dll','vcruntime140.dll','vcruntime140_1.dll')) {
    $files[$dll] = Join-Path $crt.FullName $dll
}
$files['Play.md'] = Join-Path $root 'docs\PLAY.md'
$files['Notices/WickedEngine.txt'] = Join-Path $WickedRoot 'LICENSE.txt'
$files['Notices/WickedEngine-Third-Party.txt'] = Join-Path $WickedRoot 'third_party_software.txt'
$files['Notices/V8-fdlibm.txt'] = Join-Path $root 'third_party\fdlibm\LICENSE.txt'
foreach ($source in $files.Values) {
    if (!(Test-Path -LiteralPath $source -PathType Leaf) -or !(Get-Item -LiteralPath $source).Length) {
        throw "Missing or empty file $source"
    }
}
foreach ($process in Get-Process -Name Wildsong -ErrorAction SilentlyContinue) {
    if ($process.Path -eq "$base\Wildsong.exe") { throw "The packaged game is running at $base." }
}
[IO.Directory]::CreateDirectory($base) | Out-Null
$hashes = foreach ($name in $files.Keys) {
    $dest = Join-Path $base $name
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest)) | Out-Null
    Copy-Item -LiteralPath $files[$name] -Destination $dest -Force
    (Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + $name
}
[IO.File]::WriteAllLines("$base\SHA256SUMS", [string[]]$hashes, [Text.Encoding]::ASCII)
$zipTemp = "$archive.$([guid]::NewGuid().ToString('N')).tmp"
try {
    $zip = [IO.Compression.ZipFile]::Open($zipTemp, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($name in @($files.Keys) + @('SHA256SUMS')) {
            $source = Join-Path $base $name
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $source,
                "Wildsong/$name", [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally { $zip.Dispose() }
    if ([IO.File]::Exists($archive)) {
        [IO.File]::Replace($zipTemp, $archive, [NullString]::Value)
    } else { [IO.File]::Move($zipTemp, $archive) }
} finally {
    if ([IO.File]::Exists($zipTemp)) { Remove-Item -LiteralPath $zipTemp }
}
$hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$archive.sha256", "$hash  Wildsong-Windows-x64.zip", [Text.Encoding]::ASCII)
Write-Output ("{0} game files, {1:N1} MiB compressed" -f $files.Count, ((Get-Item -LiteralPath $archive).Length/1MB))
Write-Output "$base\Wildsong.exe"
Write-Output $archive
Write-Output "SHA256 $hash"
