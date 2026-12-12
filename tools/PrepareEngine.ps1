param(
    [string]$WickedRoot,
    [string]$Destination
)
$ErrorActionPreference = 'Stop'
if (!$WickedRoot) {
    $sdk = if ($env:WICKED_HOME) { $env:WICKED_HOME } else { Join-Path $env:USERPROFILE 'tools\WickedEngine' }
    $WickedRoot = Join-Path $sdk 'source'
}
if (!$Destination) { $Destination = "$PSScriptRoot\..\build\Release" }
$sample = Join-Path $WickedRoot 'build\Samples\Template_Windows'
$engine = Join-Path $WickedRoot 'build\WickedEngine'
$cache = "$PSScriptRoot\..\build\engine-cache"
$shaders = @('imageVS.cso','imagePS.cso')
function Install-WildsongRuntime([string]$Source) {
    $blobs = foreach ($name in $shaders) {
        $path = Join-Path $Source "shaders\hlsl6\$name"
        if (!(Test-Path -LiteralPath $path -PathType Leaf)) { return $false }
        $path
    }
    $dir = Join-Path $Destination 'shaders\hlsl6'
    [IO.Directory]::CreateDirectory($dir) | Out-Null
    foreach ($blob in @($blobs) + @("$engine\dxcompiler.dll")) {
        $target = if ($blob.EndsWith('.dll')) { $Destination } else { $dir }
        $file = Join-Path $target ([IO.Path]::GetFileName($blob))
        if (!(Test-Path -LiteralPath $file) -or
            (Get-FileHash -LiteralPath $file).Hash -ne (Get-FileHash -LiteralPath $blob).Hash) {
            Copy-Item -LiteralPath $blob -Destination $file -Force
        }
    }
    Write-Host "Staged Wicked image shaders from $Source"
    return $true
}
# The custom forward path only asks Wicked for the two image shaders.
# Never rebuild the SDK. Prefer the verified sample, then our local cache.
if (Install-WildsongRuntime $sample) { return }
if (Install-WildsongRuntime $cache) { return }
[IO.Directory]::CreateDirectory($cache) | Out-Null
# The prebuilt compiler has no -j option. Its child process inherits a mask
# with at most six logical processors, and runs before the C++ build.
$hostProcess = [System.Diagnostics.Process]::GetCurrentProcess()
$original = $hostProcess.ProcessorAffinity.ToInt64()
$mask = 0L
$used = 0
foreach ($index in 0..62) {
    $bit = 1L -shl $index
    if ($original -band $bit) {
        $mask = $mask -bor $bit
        $used++
        if ($used -eq 6) { break }
    }
}
Push-Location -LiteralPath $cache
try {
    $hostProcess.ProcessorAffinity = [IntPtr]$mask
    & "$engine\offlineshadercompiler.exe" hlsl6 *> 'offline.log'
    if ($LASTEXITCODE -ne 0) {
        Get-Content offline.log -TotalCount 50
        throw "Offline shader compilation failed. See $cache\offline.log"
    }
    Get-Content offline.log -Tail 4
} finally {
    $hostProcess.ProcessorAffinity = [IntPtr]$original
    Pop-Location
}
if (!(Install-WildsongRuntime $cache)) { throw 'Wicked image shaders were not generated.' }
