$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$third = Join-Path $root "third_party"
$mem = Join-Path $third "mem"
$imguiOut = Join-Path $third "imgui"
$work = Join-Path $root "_fetch"

function Get-Latest($repo) {
    $headers = @{ "User-Agent" = "dma-base-fetch"; "Accept" = "application/vnd.github+json" }
    return Invoke-RestMethod -Headers $headers -Uri "https://api.github.com/repos/$repo/releases/latest"
}

Write-Host "fetching MemProcFS"
$memRel = Get-Latest "ufrisk/MemProcFS"
$memAsset = $memRel.assets | Where-Object { $_.name -match "win_x64" -and $_.name -match "\.zip$" -and $_.name -notmatch "latest" } | Select-Object -First 1
if (-not $memAsset) { throw "MemProcFS win_x64 zip was not on the latest release" }

Write-Host "fetching ImGui"
$imguiRel = Get-Latest "ocornut/imgui"

if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force -Path $work, $mem, $imguiOut | Out-Null

$memZip = Join-Path $work "mem.zip"
Invoke-WebRequest -Uri $memAsset.browser_download_url -OutFile $memZip -UseBasicParsing
Expand-Archive -Path $memZip -DestinationPath (Join-Path $work "mem") -Force
$memRoot = Join-Path $work "mem"
$wanted = @(
    "vmmdll.h", "leechcore.h", "vmm.lib",
    "vmm.dll", "leechcore.dll", "FTD3XX.dll", "FTD3XXWU.dll",
    "leechcore_driver.dll", "dbghelp.dll", "symsrv.dll", "vcruntime140.dll",
    "info.db"
)
foreach ($name in $wanted) {
    $found = Get-ChildItem -Path $memRoot -Recurse -Filter $name | Select-Object -First 1
    if (-not $found) { throw "MemProcFS archive is missing $name" }
    Copy-Item -Force $found.FullName (Join-Path $mem $name)
}

$imguiZip = Join-Path $work "imgui.zip"
Invoke-WebRequest -Uri "https://github.com/ocornut/imgui/archive/refs/tags/$($imguiRel.tag_name).zip" -OutFile $imguiZip -UseBasicParsing
Expand-Archive -Path $imguiZip -DestinationPath (Join-Path $work "imgui") -Force
$imguiRoot = Get-ChildItem (Join-Path $work "imgui") -Directory | Select-Object -First 1
if (-not $imguiRoot) { throw "ImGui archive had no source root" }

$sources = @(
    "imconfig.h", "imgui.h", "imgui.cpp", "imgui_draw.cpp", "imgui_internal.h",
    "imgui_tables.cpp", "imgui_widgets.cpp",
    "imstb_rectpack.h", "imstb_textedit.h", "imstb_truetype.h"
)
foreach ($name in $sources) {
    Copy-Item -Force (Join-Path $imguiRoot.FullName $name) (Join-Path $imguiOut $name)
}
$backends = Join-Path $imguiOut "backends"
New-Item -ItemType Directory -Force -Path $backends | Out-Null
foreach ($name in @("imgui_impl_dx11.cpp", "imgui_impl_dx11.h", "imgui_impl_win32.cpp", "imgui_impl_win32.h")) {
    Copy-Item -Force (Join-Path $imguiRoot.FullName "backends\$name") (Join-Path $backends $name)
}

@"
memprocfs $($memRel.tag_name)
imgui $($imguiRel.tag_name)
"@ | Set-Content -Encoding ascii (Join-Path $third "versions.txt")

Remove-Item -Recurse -Force $work
Write-Host "fetched MemProcFS $($memRel.tag_name), ImGui $($imguiRel.tag_name)"
