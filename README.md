# Need for Speed: Carbon Collector's Edition – Recompiled

A native PC port of **Need for Speed: Carbon Collector's Edition for the Xbox 360**, made by
static recompilation with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk). The
game's PowerPC code is translated to C++ ahead of time and compiled for x86-64; graphics run
on Vulkan.

**Version 0.77 – public test build.** The game is playable from start to finish as far as we
know, but only a part of the Career has been tested. Please report what you find (see
[Reporting problems](#reporting-problems)).

> **No game files are included.** You need your own copy of the game: a disc image (`.iso`) of
> the **Collector's Edition** (title ID `454107EC`, `default.xex` version 0.0.0.7) or the
> files extracted from it. Other editions (the regular release, other regions) have a
> different executable and will not run; the game checks this at startup.

This project is not affiliated with or endorsed by Electronic Arts, Microsoft or Xbox. All
trademarks belong to their respective owners. It does not promote piracy: use a dump of a disc
you own.

## Features

- Runs natively, no emulator: 30 fps like the Xbox 360, or 60/120/240 fps with the race clock,
  physics and AI still in real time.
- Two graphics profiles:
  - **Original** (default): 1280×720, the console's 30 fps, accurate EDRAM emulation,
    nothing added. Meant to look exactly like the Xbox 360.
  - **Remix**: internal resolution and frame rate that follow your monitor (1440p on 1080p
    and 1440p screens, 4K on 4K screens; up to 165 fps) and 16× anisotropic filtering.
- Widescreen and ultrawide, by default matching your monitor (21:9, 32:9 or any ratio wider
  than 16:9): more view to the sides, HUD at the screen edges, videos and loading screens kept
  at 16:9.
- Controller and keyboard at the same time.
- "PC SETTINGS" and "EXIT TO DESKTOP" in the main menu. The online options are gone, because
  they only say that Xbox Live can't be reached.
- A race pauses when you open PC SETTINGS. When another window is active (a browser on a
  second monitor, say) the game keeps running and the controller keeps working; PC SETTINGS
  can make it pause instead.
- With Remix the game skips the logos and intro videos and goes straight to the main menu.

## Requirements

- Windows 10/11, 64-bit.
- A GPU with Vulkan 1.3. Tested on an NVIDIA RTX 5080; Original needs
  little, Remix at 120 fps wants a recent mid-range card or better. On a PC with two GPUs
  (most gaming laptops) the game renders on the dedicated one.
- The [Microsoft Visual C++ Redistributable 2015–2022 (x64)](https://aka.ms/vs/17/release/vc_redist.x64.exe).
- Your Collector's Edition disc image (about 7.3 GB).
- A folder you can write to: not `Program Files`, because settings and logs go next to
  `nfsc.exe`.

## Installing and starting

1. Download the release zip and extract it anywhere.
2. Start `nfsc.exe`. Choose the Remix profile and other options later under PC SETTINGS
   in the main menu.
3. On the first start a file dialog asks for the game. Choose either
   - the disc image (`.iso`), or
   - `default.xex` in a folder with the extracted disc.

   The choice is remembered (in `Documents\nfsc\game_path.txt`; delete that file to choose
   again). Instead of using the dialog you can also put the `.iso` or a folder named `game`
   next to `nfsc.exe`, or start with `--game_data_root="path to the iso or folder"`.

"Cannot connect to Xbox Live!" at startup is expected. Savegames are stored in
`Documents\nfsc`, the shader cache in `%LOCALAPPDATA%\nfsc\cache`.

**RecompLauncher:** the launcher asks for your disc image (or folder) once, checks it and
starts the game with it. Savegames and shader cache then live in the game's own `recompdata`
folder, which the launcher backs up and keeps through updates. Played Career before, outside
the launcher or with v0.76 or older? Copy the folder `Documents\nfsc\B13EBABEBABEBABE` into
`recompdata\user` in the game's folder.

**Portable mode:** choose *Save location* > *Next to nfsc.exe* in PC SETTINGS (Advanced), or put
`portable = true` in `nfsc.toml`. Savegames and shader cache then live in a `userdata` folder
next to `nfsc.exe`, so the whole folder can move to another PC; with a `game` folder or `.iso`
next to it, you don't have to choose anything there. The first time, your savegames and cache
are copied there; the originals stay where they are and are not updated any more.

## Controls

An Xbox controller and the keyboard work at the same time.

| Keyboard | |
|---|---|
| `W` `A` `S` `D` | Steer / navigate; `W` and `S` are also throttle and brake |
| `E` / `Q` | Throttle / brake |
| `Space` or `Enter` / `Backspace` | A / B (accept / back) |
| `L` / `P` | X / Y |
| `Esc` / `Tab` | Start (pause, skip a video) / Back |
| `F11` | Fullscreen ↔ window |
| `F1` | PC settings (also in the main menu) |
| `F4` | All settings, for advanced use |
| `F3` | Performance overlay |
| `` ` `` | Console, for advanced use |
| `Alt+F4` | Quit (or EXIT TO DESKTOP in the main menu) |

## Settings

The main ones are in **PC SETTINGS** (main menu or `F1`): graphics profile, frame rate limit,
aspect ratio, fullscreen or window, the intro videos, what happens when another window is
active, keyboard controls, and under Advanced the resolution, texture filtering and save
location. Use a controller (A select, B back), the keyboard (WASD or arrows,
`Space`, `Backspace`) or the mouse. "Profile: ..." means the graphics profile's value.
**Apply** saves to `nfsc.toml` next to `nfsc.exe`; settings marked with `*` restart the game.

Every setting can also be set in the advanced settings window (`F4`), in `nfsc.toml`, or on the
command line (`--name=value`). Settings you change yourself always win over the profile.
Setting names have a scope, such as `nfsc.profile` or `gpu.vsync`; the names of earlier
versions without a scope (`profile`, `fullscreen`, ...) still work.

| Setting | Values | |
|---|---|---|
| `nfsc.profile` | `original`, `remix` | Graphics profile (restart) |
| `nfsc.aspect_ratio` | `auto`, `16:9`, `21:9`, `32:9`, `W:H` | Render aspect ratio (restart) |
| `nfsc.frame_rate_limit` | `monitor`, `30`, `60`, `120`, `240` | Frame rate limit (applies at once) |
| `gpu.resolution_scale_x` / `_y` | `1`, `2`, `3` | Internal resolution: 720p, 1440p, 4K (restart) |
| `ui.fullscreen` | `true`, `false` | |
| `ui.monitor` | `1`, `2`, ... | Monitor to open on; `0` is the main one |
| `gpu.vulkan.device` | `0`, `1`, ... | GPU to render on (restart); by default the dedicated one |
| `nfsc.skip_intro` | `true`, `false` | Skip logos and videos up to the main menu |
| `nfsc.pause_in_background` | `true`, `false` | Pause a race and ignore the controller while another window is active (default `false`) |
| `nfsc.portable` | `true`, `false` | Savegames and shader cache next to `nfsc.exe` (restart) |
| `app.cache_root` | path | Shader cache folder (restart) |

Example `nfsc.toml` for an ultrawide monitor:

```toml
[nfsc]
profile = "remix"
aspect_ratio = "21:9"
```

## Known issues

- Only tested on NVIDIA (RTX 5080, Windows 11). AMD and Intel GPUs have not been tested.
- Career: tested up to the first races, the Career hub, the world map, the safehouse and free
  roam; the rest of the story (territories, crew, canyon duels) has not been played through.
- Split screen has not been tested (needs a second controller).
- The Vulkan "immediate" present mode shows a black screen on NVIDIA; the profiles turn it
  off.
- Smart App Control can block the executable; it is not signed.

## Reporting problems

Open an issue on GitHub with what you did, what happened, your GPU, your monitor's refresh
rate and the profile and settings you used. The log files are in the `logs` folder next to
`nfsc.exe`; attach the one from the session where it happened. After a crash the game also
writes a dump file (`.dmp`) there and tells you where it is; attach that too.

**Privacy:** nothing is ever sent anywhere. The game only writes log files on your own PC;
you decide whether to share one. `--nfsc.log_fps=true` adds the frame rate to the log once a
second.

## Building from source

> **Just want to play?** You don't need any of this. Download the release zip and follow
> [Installing and starting](#installing-and-starting).

The repository contains only our own code: the project (`nfsc/`), the hooks for widescreen,
frame rate and the menu option (`nfsc/src/`), and our changes to the ReXGlue SDK
(`patches/rexglue-sdk/`). The recompiled game code is generated from your own `default.xex`
during the build.

Toolchain (Windows): LLVM/Clang 22 or newer, Visual Studio 2022 Build Tools (*Desktop
development with C++*), CMake 4, Ninja, Git and Python 3.12. The Vulkan headers and the Vulkan
Memory Allocator come with the SDK; no Vulkan SDK is needed. Put `C:\Program Files\LLVM\bin`
first in `PATH`. The project uses ReXGlue SDK 0.15.0.

```bash
# 1. Extract the disc
python tools/xdvdfs.py extract "path/to/your/disc.iso" game

# 2. Get, patch and build the SDK (once)
bash tools/setup-sdk.sh
cd sdk/rexglue-sdk
cmake --preset win-amd64 -DREXGLUE_BUILD_TESTS=OFF
cmake --build out/build/win-amd64 --config Release --target install

# 3. Build the game. The recompilation runs as part of the build; the first build stops
#    after it, so run both commands once more.
cd ../../nfsc
cmake --preset win-amd64
cmake --build --preset win-amd64-release
```

`python tools/package-release.py` puts a build together as a release folder and zip.

Development notes (in Dutch): [docs/DEVELOPMENT.nl.md](docs/DEVELOPMENT.nl.md) and
[ROADMAP.md](ROADMAP.md).

## License

Our code is licensed under the BSD 3-Clause License (see [LICENSE](LICENSE)), like the ReXGlue
SDK. Release builds include third-party libraries under their own licenses (see the
`licenses` folder in the release). The game itself and everything generated from it remain
the property of Electronic Arts.
