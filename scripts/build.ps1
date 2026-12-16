param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$lib = Join-Path $root "third_party\mem\vmm.lib"
if (-not (Test-Path $lib)) {
    & (Join-Path $PSScriptRoot "fetch.ps1")
}

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
if (-not $msbuild) { throw "msbuild was not found" }

& $msbuild (Join-Path $root "dma-base.vcxproj") /m /v:m /p:Configuration=$Configuration /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw "build failed" }

$exe = Join-Path $root "build\$Configuration\dma-base.exe"
if (-not (Test-Path $exe)) { throw "exe was not produced" }
Write-Host "built $exe"
