param(
    [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
Set-Location $root

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw 'Visual Studio Installer/vswhere.exe not found. Install Visual Studio C++ x86 build tools.'
}

$msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -Last 1
if (-not $msbuild -or -not (Test-Path $msbuild)) {
    throw 'MSBuild not found.'
}

Write-Host "Building Win32/x86 $Configuration..."
& $msbuild '.\cs16cldll.sln' /m /t:Build "/p:Configuration=$Configuration" /p:Platform=x86
if ($LASTEXITCODE -ne 0) { throw "MSBuild failed with code $LASTEXITCODE" }

$dll = Join-Path $root "build\$Configuration\client.dll"
if (-not (Test-Path $dll)) { throw "Build finished but client.dll was not found at $dll" }

& (Join-Path $root 'scripts\verify-client.ps1') -Path $dll

$out = Join-Path $root 'CS16-CUSTOM-CLIENT'
New-Item -ItemType Directory -Force -Path $out | Out-Null
Copy-Item $dll (Join-Path $out 'client.dll') -Force
Copy-Item (Join-Path $root 'README_CUSTOMCLIENT.txt') (Join-Path $out 'README.txt') -Force
New-Item -ItemType Directory -Force -Path (Join-Path $out 'customclient') | Out-Null
Copy-Item (Join-Path $root 'customclient\customclient.cfg') (Join-Path $out 'customclient\customclient.cfg') -Force

Write-Host ''
Write-Host "READY: $out"
Write-Host 'Copy client.dll to Half-Life\cstrike\cl_dlls\client.dll after backing up the original.'
