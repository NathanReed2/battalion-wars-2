# Battalion Wars 2 USA/EU/JAP Source Code

![Battalion Wars 2: 100 % decompiled, 100 % fully linked, 100 % data matched](docs/card.png)

![Every source file of main.dol, sized by its code: all matched](docs/progress.svg)

Source code for Battalion Wars 2 (Wii). One source tree builds the `main.dol` of each of the game's three versions,
byte for byte the same as the one on its disc (SHA-1s in `main.dol.sha1`):

| version | region | built | `BUILD_VERSION` |
|---|---|---|---|
| `RBWE01` | North America | Sep 7 2007 | `BW2_US` (0) |
| `RBWP01` | Europe | Oct 18 2007 | `BW2_EU` (1) |
| `RBWJ01` | Japan (Totsugeki!! Famicom Wars VS) | Dec 17 2007 | `BW2_JP` (2) |

The versions differ in `#if BUILD_VERSION` blocks (`include/game/version.h`): the later builds keep the earlier ones'
fixes, so most read `BUILD_VERSION >= BW2_EU`. Each version has its own linker script, `ldscript/<version>.lcf`.

| directory | contents |
|---|---|
| `src/game`, `include/game` | the game |
| `src/physx`, `include/physx` | PhysX 2 physics engine |
| `src/lua`, `include/lua` | Lua 5.0.2 (runs the mission scripts) |
| `src/revolution`, `include/revolution` | Wii SDK, DWC (Nintendo Wi-Fi Connection), GameSpy, Bluetooth stack |
| `src/MSL_C`, `src/Runtime.PPCEABI.H`, `src/TRK_MINNOW_DOLPHIN`, `src/THPPlayer` | C library, runtime, debugger stub, video player |

## Building

You need:

- Python 3.8 or newer and [ninja](https://ninja-build.org/) (`pip install ninja` works).
- Metrowerks CodeWarrior for GameCube compilers. They are not included. Put them in `compilers/GC/<version>/`:

  | version | used for | files |
  |---|---|---|
  | `3.0a5.2` | the game, PhysX, Lua, runtime, most of the SDK; also the linker | `mwcceppc.exe`, `mwldeppc.exe` |
  | `3.0a5` | the SDK's HTTP and VF libraries | `mwcceppc.exe` |
  | `3.0a3` | MSL (C library), the Bluetooth stack | `mwcceppc.exe` |
  | `2.7` | MetroTRK (debugger stub) | `mwcceppc.exe` |

  Each folder also needs the DLLs its compiler comes with (`lmgr*.dll`). `--compilers DIR` points elsewhere.

Then, for North America:

```
python configure.py
ninja
ninja check
```

`build/RBWE01/main.dol` is the result; `ninja check` compares it with its SHA-1 in `main.dol.sha1`. For the other
versions, configure with `--version`:

```
python configure.py --version RBWP01
ninja
ninja check
```

Each version builds into `build/<version>/`; `build.ninja` is for the version configured last.

On Linux and macOS the Windows compilers run under [wibo](https://github.com/decompals/wibo), which `configure.py`
downloads; `--wrapper wine` uses Wine instead.

The build downloads these tools from their GitHub releases into `build/tools`:

| tool | version | licence |
|---|---|---|
| [decomp-toolkit](https://github.com/encounter/decomp-toolkit) (`elf2dol`) | 1.8.3 | MIT / Apache-2.0 |
| [sjiswrap](https://github.com/encounter/sjiswrap) (Shift-JIS source text) | 1.2.2 | MIT |
| [gc-wii-binutils](https://github.com/encounter/gc-wii-binutils) (assembler for two `.s` files) | 2.42-2 | GPL-3.0 |
| [wibo](https://github.com/decompals/wibo) (Linux / macOS only) | 1.0.3 | MIT |

To play the result you need your own copy of the game in the same version: the built `main.dol` replaces the one in
its `sys/` folder.

## Licence

The project's code is under the MIT licence (`LICENSE`). Third-party parts keep their own licences: see `LICENSES/README.md`.
Battalion Wars is a trademark of Nintendo. This repository contains no game data.
