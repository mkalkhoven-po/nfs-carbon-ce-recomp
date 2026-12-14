# v0.77 – public test build

Fifth public test build of the Need for Speed: Carbon Collector's Edition (Xbox 360)
recompilation. Requires your own disc image or extracted disc of the **Collector's Edition**
(title ID 454107EC, version 0.0.0.7); see the README.

## New in this version

- **Newer engine underneath.** The game now runs on version 0.15 of the ReXGlue SDK, with many
  fixes and speed-ups in the recompiler and the emulated Xbox 360 GPU and system.
- **Two monitors.** When another window is active, such as a browser on your second monitor,
  the game keeps running and your controller keeps working. Before, it paused and ignored the
  controller. If you prefer the pause, choose it in PC SETTINGS (*When another window is
  active*).
- **Laptops with two GPUs** now render on the dedicated graphics card instead of the built-in
  chip. `gpu.vulkan.device` picks another one.
- **Frame rate limit at once.** A new limit in PC SETTINGS applies straight away, without a
  restart.
- **RecompLauncher.** The release now tells RecompLauncher how to set the game up: it asks for
  your disc image (or folder) once, checks it, and starts the game with it.
- Each log now starts with one line with the version, profile, graphics settings and monitor,
  which makes reports easier to follow.

## Changed

- **Keyboard.** `W` and `S` now also give throttle and brake, `Esc` is Start (pause, skip a
  video) and `Enter` confirms. `E`, `Q`, `Space` and `Backspace` work as before. If you changed
  keys yourself, yours stay; *Reset keys* in PC SETTINGS gives the new layout.
- The save screen calls the storage device "Hard Drive" instead of "Dummy HDD".
- A disc image of another edition of Carbon (all have title ID 454107EC) now gets a message
  that names its media ID and explains that only the Collector's Edition works.
- **Vulkan only.** The game always renders with Vulkan, the graphics API we test. The Direct3D
  12 choice in PC SETTINGS is gone; if you had picked it, the game switches back to Vulkan.
- Through RecompLauncher, savegames and the shader cache live in the game's own `recompdata`
  folder, which the launcher backs up. If you played Career before outside the launcher or with
  v0.76 or older, copy `Documents\nfsc\B13EBABEBABEBABE` into `recompdata\user` in the game's
  folder. Started on its own, the game keeps using `Documents\nfsc` as before.

## Upgrading

Extract into a new folder, or over the old one. Your savegames and settings stay where they
were. The new SDK builds its shader cache again on the first run, which can stutter briefly
at first.

## Not tested yet

- The rest of the Career story (territories, crew, canyon duels).
- Split screen, and a real controller in PC SETTINGS (tested with the keyboard).
- AMD and Intel GPUs, and laptops with two GPUs.

## Reporting problems

Open an issue with what happened, your GPU, your monitor's refresh rate, the profile and
settings, and the log file (and dump file, after a crash) from the `logs` folder next to
`nfsc.exe`. Nothing is sent anywhere automatically.
