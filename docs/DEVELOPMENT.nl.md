# Need for Speed Carbon – Xbox 360 recompilatie

Static recompilation van NFS Carbon (Xbox 360, US, title ID `454107EC`, v0.0.0.7)
met de [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

> Game-bestanden (de ISO, `game/`) en alles wat eruit gegenereerd wordt
> (`nfsc/generated/default/`) zijn auteursrechtelijk beschermd: nooit committen of delen.

## Mappen

| Map | Inhoud |
|---|---|
| `*.iso` | Eigen dump van de disc (XGD2) |
| `game/` | Volledig uitgepakte disc: `default.xex`, `NFS/ZZDATA*.BIN`, `Movies/` |
| `tools/` | `xdvdfs.py` (disc uitpakken), `xexinfo.py` (XEX-header dumpen), `setup-sdk.sh` |
| `tools/re/` | Reverse-engineering: `strings.py`, `xrefs.py` (lis/addi-verwijzingen), `disasm.py` (disassembly uit de gegenereerde code) |
| `sdk/rexglue-sdk/` | ReXGlue SDK v0.15.0 als git-submodule (upstream, tag `v0.15.0`, commit `0a5135f`) |
| `patches/rexglue-sdk/` | Onze aanpassingen op de SDK, toegepast door `setup-sdk.sh` |
| `nfsc/` | Het recompilatie-project |
| `nfsc/config/functions.toml` | Handmatige functiegrenzen voor `default.xex` |

## Toolchain (Windows)

- LLVM/Clang 22 of nieuwer (`winget install LLVM.LLVM`; SDK v0.14+ eist 22 op Windows)
- VS 2022 Build Tools met de workload *Desktop development with C++* (MSVC 14.44, Windows SDK 10.0.26100)
- CMake 4.x, Ninja, Git, Python 3.12
- Geen Vulkan SDK meer: sinds SDK v0.12 zijn de Vulkan-headers en VMA submodules van de SDK

Zet `C:\Program Files\LLVM\bin` vooraan in `PATH` voordat je bouwt.

## Opnieuw opbouwen

```bash
# 1. Disc uitpakken
python tools/xdvdfs.py extract "Need for Speed - Carbon - Collector's Edition.iso" game

# 2. SDK ophalen, patchen en bouwen (eenmalig). setup-sdk.sh haalt de submodules op,
#    vervangt git-symlinks (Windows checkt die uit als tekstbestand) en past patches toe.
bash tools/setup-sdk.sh
cd sdk/rexglue-sdk
cmake --preset win-amd64 -DREXGLUE_BUILD_TESTS=OFF   # Ninja Multi-Config
cmake --build out/build/win-amd64 --config Release --target install

# 3. Project bouwen (codegen draait automatisch mee). De eerste build stopt na codegen,
#    omdat de gegenereerde bronnen pas bij de volgende configure meedoen: beide nog eens.
cd ../../nfsc
cmake --preset win-amd64
cmake --build --preset win-amd64-release
```

## Lokale aanpassingen aan de SDK

Staan als patch in `patches/rexglue-sdk/` (de submodule wijst naar ongewijzigd upstream).
Overgezet naar SDK v0.15.0 op 14-12; van de drie patches voor v0.11 is er één over.

- `0001-vulkan-hoist-shared-memory-uploads.patch` (Vulkan command processor, deferred command
  buffer, shared memory): de game schrijft vertexdata vlak voor elke draw; de backend uploadt
  die per draw en breekt daarvoor elke keer de render pass af. Nu gaan uploads tijdens een
  render pass naar een plek vóór die render pass, zolang geen draw in die pass de pagina's al
  gelezen heeft (anders de oude route). Uit te zetten met
  `gpu.vulkan.hoist_shared_memory_uploads = false`. Op v0.11 in het hoofdmenu (Remix, limiet
  240): 151 fps zonder, 188–196 met. Upstream-PR #536 (hetzelfde idee) is gesloten zonder
  merge, dus dit blijft een eigen patch. Was v0.11-patch 0002, zonder het deel uit #535 (zit
  sinds v0.12 upstream).
- `0002-xma-clear-output-valid-on-empty-ring.patch` (XMA-decoder in de kernel): upstream #738
  wist `output_buffer_valid` alleen nog als de decoder in die ronde iets schreef. Carbon wacht
  aan het begin van elke race tot zijn streamdecoder leeg is en die vlag gewist is; zonder deze
  patch blijft de game na het laadscherm hangen (geen frames meer, een audiothread blijft
  `XMAIsInputBuffer0Valid` pollen). De patch zet alleen die ene regel terug naar het gedrag van
  vóór #738; de rest van #738 blijft. Upstream gemeld als #771.

Vervallen bij de overstap naar v0.15:

- v0.11-0001 (disc-image als `title.game_root`): upstream sinds v0.13 (Cioscos); v0.14
  accepteert ook STFS/SVOD-pakketten.
- v0.11-0003 (`gpu.xenos.present_aspect`): upstream sinds v0.12, met dezelfde naam. Onze code
  zet hem nu op de titellaag, zodat hij nooit in `nfsc.toml` belandt.
- De fps-limiet gaat via `gpu.vblank_rate` (onze PR #555, upstream sinds v0.12) in plaats van
  `ui.video_mode_refresh_rate`: een andere limiet in PC SETTINGS werkt meteen, zonder herstart.
  Het oude `guest_vblank_rate` is een alias daarvan.

Let op bij v0.15: `IInputSystem::GetState` nooit vanaf de UI-thread aanroepen. Een gamethread
die de pad leest houdt het slot van het invoersysteem vast terwijl de SDL-driver op de
UI-thread wacht; zo liep PC SETTINGS (F1) vast. `pad.cpp` leest de pad daarom met een eigen
thread zolang het venster open is.

Eerder vervallen (v0.10 → v0.11): codegen-fix na `bctr` (upstream, onze PR #554),
`log_swap_rate`, hot pages (op v0.11 ~30 fps in het menu; niet onderzocht), de mutex in
`InputSystem`, en AMD FidelityFX (CAS/FSR, niet meer in de SDK).

## Spelen

```bash
cd nfsc/out/build/win-amd64/Release
./nfsc.exe --game_data_root="E:/Need for Speed Carbon - Recomp/game"
```

De build zet alle SDK-modules (`rex*.dll`, `SDL3.dll`) zelf naast `nfsc.exe`. De SDK kiest op
Windows standaard Direct3D 12; beide profielen zetten `gpu.driver = "vulkan"`.

### Grafische profielen

`--nfsc.profile=original` (standaard) of `--nfsc.profile=remix`, of `profile = "remix"` onder
`[nfsc]` in `nfsc.toml` naast de exe (de oude naam `profile` zonder scope werkt ook). Een
profiel schrijft zijn waarden in de titellaag van de SDK; wat je zelf zet (toml, commandoregel,
F1, F4) gaat altijd voor.

| Instelling | original | remix |
|---|---|---|
| EDRAM-emulatie (`gpu.vulkan.render_target_path`) | `fsi` (interlock, nauwkeurig) | `fbo` (host render targets, snel) |
| Interne resolutie (`gpu.resolution_scale_x/y`) | 1 (1280×720) | 2 of 3, naar de monitor |
| Anisotrope filtering (`gpu.anisotropic_override`) | -1 (wat de game vraagt) | 5 (16×) |
| Native 2× MSAA | aan | aan |
| Framerate (`nfsc.frame_rate_limit`) | 30 fps (zoals de 360) | `monitor` |
| Intro overslaan (`nfsc.skip_intro`) | uit | aan |

In zij-aan-zij vergelijkingen (menu, race-start) was `fbo` niet van `fsi` te onderscheiden; hoge
snelheid met bewegingseffecten is nog niet vergeleken. Wie toch het nauwkeurige pad wil in
Remix: `gpu.vulkan.render_target_path = "fsi"` (onder `[gpu.vulkan]`: `render_target_path`).

### Hogere framerate

`--nfsc.frame_rate_limit=120` (of 240) verhoogt de cap via de vblank-rate van de gast
(`gpu.vblank_rate`, werkt meteen); de simulatie rekent met de klok, dus
race-klok en physics blijven realtime. Op een RTX 5080 haalt een race op 120 gemiddeld ~117
fps (minimum ~80–90), op 240 ~125 (menu ~175), bij ~50% GPU; de grens is de emulatie van de
GPU-commando's op de CPU (metingen op SDK v0.10). `--nfsc.log_fps=true` logt elke seconde de fps
en het traagste frame.
Eerder is op 240 en hoger een paar keer een GPU-fout opgetreden in de race (NVIDIA Xid 13, zie
ROADMAP); sinds SDK-patch 0006 niet meer gezien (5 runs op 240, ~17 op 1000).

### Ultrawide

`--nfsc.aspect_ratio=21:9` (of `32:9`, of een eigen `B:H`; standaard `auto`) laat de game in die
verhouding renderen: 3D-beeld (meer zicht opzij, niet uitgerekt) en HUD aan de randen.
Video's en laadschermen blijven 16:9 (op een breed scherm met zwarte balken). Op een 16:9-scherm zie je het
beeld in letterbox. Rendert op 720 × B/H breed (21:9 = 1680, 32:9 = 2560, maximum); de
hoofdscène gaat dan van 4× naar 2× MSAA om in de EDRAM te passen. Smaller dan 16:9 kan niet.
Remix (2×) met 21:9 haalt in races op 120 gemiddeld ~117 fps (minimum ~78), RTX 5080.

Vulkan-presentatiemodus *immediate* geeft op NVIDIA een zwart beeld; de profielen zetten
`gpu.vulkan.allow_present_mode_immediate = false` (mailbox/FIFO werken). Smart App Control moet uit staan,
anders blokkeert Windows elke nieuw gebouwde `.exe`.

De gegenereerde game-code wordt ook in Debug met `-O2` gecompileerd: op `-O0` haalden de
video's maar ~11 fps in plaats van 30 en liepen ze steeds verder achter op de audio.

## Status

24-10-2026: start op, speelt de logo's, intro-video's en de openingscinematic af en komt via
het titelscherm in het **hoofdmenu** (3D-garage rendert correct). Navigeren werkt met controller
en toetsenbord (o.a. MY CARS openen en terug). Stabiel en zonder fouten in de log. "Cannot
connect to Xbox Live!" bij het opstarten is verwacht. Career/races nog niet getest.

### Besturing en sneltoetsen

Een Xbox-controller en het toetsenbord werken tegelijk (toetsenbord staat standaard aan via
`hid.mnk_mode`). Toetsenbord: Start = `Return`, A = `Space`, B = `Backspace`, back = `Tab`,
sturen = `WASD`, gas = `E`, rem = `Q`.

| Toets | Functie |
|---|---|
| `Alt+F4` | Afsluiten (of **EXIT TO DESKTOP**, laatste optie in het hoofdmenu) |
| `F11` | Wisselen tussen schermvullend en venster (met sluitknop) |
| `F1` | PC SETTINGS (`ui.bind.pc_settings`) |
| `F3` | Debug-overlay |
| `F4` | Alle instellingen van de SDK. Let op: *Save to config* daar schrijft `nfsc.toml` helemaal opnieuw, zonder commentaar, en legt ook de waarden van het profiel vast |
| `` ` `` | Console |

Savegames komen in `Documents\nfsc`.

Opgelost: audio liep uit sync met de video's in de Debug-build (video-decodering te traag
op `-O0`; gemeten 11 vs. 30 fps, audio steeds exact 187,5 frames/s = 48 kHz / 256).

Codegen los draaien:
`sdk/rexglue-sdk/out/install/win-amd64/bin/rexglue.exe codegen nfsc/nfsc_manifest.toml`
