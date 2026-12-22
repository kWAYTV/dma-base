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

## Format

```
scripts\format.ps1
scripts\format.ps1 -Check
```

`format.ps1` runs clang-format with the repo `.clang-format` over `src\`. `-Check` changes nothing and fails on any file that is off. It uses `clang-format` from PATH, or the one that ships with the VS C++ Clang tools. `.editorconfig` sets tabs and CRLF, and VS Code formats on save.

## Run

`base.cfg` is written beside the exe on first launch.

```
process=Game.exe
module=Game.exe
menu=45
quit=35
```

`menu` and `quit` are virtual-key codes. 45 is Insert, 35 is End. A key counts when it is down on this machine or on the target machine.

Insert toggles the menu. It shows whether the FPGA is up, the target pid, and the module base. Apply saves `base.cfg` and attaches again, including when the process was not running at startup. End quits. The menu uses Dear ImGui with no custom style.

## Layout

`main.cpp` only starts `app`. Each domain is a folder with one public header and an `impl` folder. Callers include the public header.

| Path | Owns |
|---|---|
| `src/platform/mem` | FPGA session, single reads, 16-page batches, target keyboard |
| `src/config` | `base.cfg` |
| `src/overlay/window` | The transparent Direct3D window and the frame |
| `src/overlay/menu` | The stock ImGui window |
| `src/features/markers` | Per-frame drawing |
| `src/game/identity.h` | Default process, module, and window names |

`mem::read` is one read. `mem::batch` packs several reads into one FPGA round-trip.
