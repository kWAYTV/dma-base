# dma-base

Windows x64 overlay that reads a target process through a DMA board. MemProcFS drives the FPGA. The menu is stock Dear ImGui.

## Requirements

- Windows 10 or 11 x64
- Visual Studio 2022, Desktop development with C++
- A DMA board that LeechCore opens as `fpga`

## Build

```
scripts\fetch.ps1
scripts\build.ps1
```

`fetch.ps1` downloads the current MemProcFS Windows build and the current ImGui into `third_party\`. Run it again to update both. Those files are not in git.

`build.ps1` runs the fetch when `third_party` is missing, then builds Release. The exe is `build\Release\dma-base.exe`. MemProcFS DLLs are copied next to it.

`scripts\build.ps1 -Configuration Debug` builds the debug configuration.

## Run

`base.cfg` is written beside the exe on first launch.

```
process=Game.exe
module=Game.exe
menu=45
quit=35
```

`menu` and `quit` are virtual-key codes. 45 is Insert, 35 is End. Both are read on the machine running the overlay.

Insert toggles the menu. It shows whether the FPGA is up, the target pid, and the module base. Apply saves `base.cfg` and attaches again, including when the process was not running at startup. End quits.

`src/user.cpp` is the per-frame draw hook. `device::read` is one read. `device::Batch` packs several reads into one FPGA round-trip and submits at 16 pages.
