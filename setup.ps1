<#
.SYNOPSIS
  One-time setup: downloads the ReXGlue SDK, extracts your South Park: Tenorman's
  Revenge Xbox Live Arcade package and generates the recompiled C++ sources.

.EXAMPLE
  .\setup.ps1 -Package "D:\Xbox 360\Content\0000000000000000\58410B80\000D0000\0E8CE545..."
  then: sptr\build.bat sptr-release   and   launcher\build.bat Release

.EXAMPLE
  .\setup.ps1 -Package "..." -Linux
  also downloads the SDK's Linux build, for tools/linux/build_linux.sh (in Linux or WSL)
#>
param(
    # Path to your own South Park: Tenorman's Revenge Xbox Live Arcade package (STFS "LIVE" file).
    [Parameter(Mandatory = $true)][string]$Package,
    # Also download the SDK's Linux build (tools\rexglue\linux-amd64).
    [switch]$Linux
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$sdkVersion = '0.12.0'
$sdkDir = Join-Path $root 'tools\rexglue'
$rexglue = Join-Path $sdkDir 'win-amd64\bin\rexglue.exe'
$game = Join-Path $root 'game'
$assets = Join-Path $root 'sptr\assets'

# 1. ReXGlue SDK (prebuilt release), unpacked into tools\rexglue\<platform>. A folder from another SDK version is
#    replaced: sptr\CMakeLists.txt asks for exactly this one.
function Get-Sdk([string]$platform) {
    $dir = Join-Path $sdkDir $platform
    $stamp = Join-Path $dir 'sdk-version.txt'
    if ((Test-Path $stamp) -and (Get-Content $stamp -Raw).Trim() -eq $sdkVersion) { return }
    New-Item -ItemType Directory -Force $sdkDir | Out-Null
    $name = "rexglue-sdk-$sdkVersion-$platform.zip"
    $zip = Join-Path $sdkDir $name
    Write-Host "Downloading ReXGlue SDK $sdkVersion ($platform)..."
    Invoke-WebRequest -Uri "https://github.com/rexglue/rexglue-sdk/releases/download/v$sdkVersion/$name" -OutFile $zip
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    Expand-Archive -Path $zip -DestinationPath $sdkDir -Force
    Remove-Item $zip
    Set-Content -Path $stamp -Value $sdkVersion -Encoding ascii
}
Get-Sdk 'win-amd64'
if ($Linux) { Get-Sdk 'linux-amd64' }

# 2. Extract the package into game\ and link it as sptr\assets (skipped if already there).
if (-not (Test-Path (Join-Path $game 'default.xex'))) {
    Write-Host "Extracting $Package -> $game"
    & (Join-Path $root 'tools\extract_stfs.ps1') -Package $Package -OutDir $game
}
if (-not (Test-Path (Join-Path $game 'default.xex'))) { throw "default.xex not found after extraction" }
if (-not (Test-Path $assets)) { cmd /c mklink /J "$assets" "$game" | Out-Null }

# 2b. The port (hooks, addresses, overrides.toml) is made for one exact default.xex: the Xbox Live Arcade release,
#     version 0.0.0.1. Another revision would translate but crash in confusing ways, so stop here instead.
$xexSize = 3870720
$xexCrc32 = [Convert]::ToUInt32('1F353EBD', 16)
$xex = Get-Item (Join-Path $game 'default.xex')
if (-not ('SptrCrc32' -as [type])) {
    Add-Type -TypeDefinition @'
public static class SptrCrc32 {
    public static uint Of(string path) {
        var table = new uint[256];
        for (uint i = 0; i < 256; i++) { uint c = i; for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1; table[i] = c; }
        uint crc = 0xFFFFFFFFu;
        foreach (byte b in System.IO.File.ReadAllBytes(path)) crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8);
        return crc ^ 0xFFFFFFFFu;
    }
}
'@
}
$crc = [SptrCrc32]::Of($xex.FullName)
if ($xex.Length -ne $xexSize -or $crc -ne $xexCrc32) {
    $found = "default.xex: {0} bytes, CRC32 {1:X8}" -f $xex.Length, $crc
    $wanted = "{0} bytes, CRC32 {1:X8}" -f $xexSize, $xexCrc32
    throw "This package has a different version of South Park: Tenorman's Revenge ($found). The port needs the Xbox Live Arcade release, version 0.0.0.1 ($wanted)."
}
Write-Host ("default.xex is the supported version (CRC32 {0:X8})." -f $crc)

# 3. Generate the recompiled sources (rexglue logs to stderr; judge by exit code). The build runs codegen again
#    whenever its inputs change (sptr\CMakeLists.txt).
$ErrorActionPreference = 'Continue'
Push-Location (Join-Path $root 'sptr')
try {
    Write-Host "Running rexglue codegen..."
    & $rexglue codegen south_park_tr_manifest.toml 2>&1 | ForEach-Object { "$_" }
    if ($LASTEXITCODE -ne 0) { throw "codegen failed ($LASTEXITCODE)" }
} finally { Pop-Location; $ErrorActionPreference = 'Stop' }

Write-Host "`nDone. Build with: sptr\build.bat sptr-release   and   launcher\build.bat Release"
