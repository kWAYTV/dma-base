# Format first-party C++ with the repo .clang-format.
#
#   .\scripts\format.ps1
#   .\scripts\format.ps1 src\overlay\menu\impl\menu.draw.cpp
#   .\scripts\format.ps1 -Check
#
# Default root is src\.
# third_party\, build\, and _fetch\ stay out.

param(
    [switch]$Check,
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$Path
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot

function Find-ClangFormat {
    $cmd = Get-Command clang-format -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) { return $null }
    return & $vswhere -latest -products * -find "VC\Tools\Llvm\x64\bin\clang-format.exe" | Select-Object -First 1
}

$clang = Find-ClangFormat
if (-not $clang) {
    throw "clang-format was not found. Install the VS C++ Clang tools, or put clang-format on PATH."
}

function Collect-Sources([string]$root, [string[]]$pathArgs) {
    $match = '^\.(h|hpp|hh|cpp|cc|cxx)$'
    $picked = @()
    if (-not $pathArgs -or $pathArgs.Count -eq 0) {
        foreach ($name in @("src")) {
            $dir = Join-Path $root $name
            if (Test-Path $dir) {
                $picked += Get-ChildItem -Path $dir -Recurse -File | Where-Object { $_.Extension -match $match }
            }
        }
    } else {
        foreach ($p in $pathArgs) {
            $full = if ([System.IO.Path]::IsPathRooted($p)) { $p } else { Join-Path $root $p }
            if (-not (Test-Path $full)) { throw "not found: $p" }
            $item = Get-Item $full
            if ($item.PSIsContainer) {
                $picked += Get-ChildItem -Path $item.FullName -Recurse -File | Where-Object { $_.Extension -match $match }
            } else {
                $picked += $item
            }
        }
    }
    $picked | Where-Object {
        $rel = $_.FullName.Substring($root.Length).TrimStart('\', '/')
        -not ($rel -like "third_party*" -or $rel -like "build*" -or $rel -like "_fetch*")
    }
}

$files = @(Collect-Sources $Root $Path)
if ($files.Count -eq 0) {
    Write-Output "no C++ files"
    exit 0
}

$clangArgs = @("--style=file", "--fallback-style=none")
if ($Check) {
    $clangArgs += @("--dry-run", "-Werror")
} else {
    $clangArgs += "-i"
}

$failed = $false
for ($i = 0; $i -lt $files.Count; $i += 40) {
    $take = [Math]::Min(40, $files.Count - $i)
    $batch = @($files[$i..($i + $take - 1)] | ForEach-Object { $_.FullName })
    & $clang @clangArgs @batch
    if ($LASTEXITCODE -ne 0) { $failed = $true }
}

if ($failed) { exit 1 }
if ($Check) {
    Write-Output "clean ($($files.Count) files)"
} else {
    Write-Output "formatted $($files.Count) files"
}
