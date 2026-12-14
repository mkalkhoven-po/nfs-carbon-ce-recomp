# Roadmap

Doel: een recompilatie die standaard **visueel trouw** is aan de Xbox 360-versie, met een
optioneel **Remix**-profiel voor moderne hardware. Renderer: **Vulkan**.

## Profielen

- **Origineel**: 1280×720, 30 fps, native 2× MSAA, nauwkeurige EDRAM-emulatie
  (fragment shader interlock), originele gamma, geen extra post-processing.
  Doel: niet te onderscheiden van een echte 360.
- **Remix**: hogere interne resolutie, anisotrope filtering, framerate van de monitor,
  widescreen/ultrawide naar keuze. Alles los instelbaar. (CAS-verscherping zat erin tot
  SDK v0.11, die FidelityFX niet meer heeft.)

## Fases

- [x] **1. Vulkan + trouwe basis**: Vulkan-backend in de SDK aan en standaard, EDRAM via
      interlock, vergelijken met D3D12, profiel "Origineel" vastleggen.
      *Klaar (24-10). Vulkan- en D3D12-beeld identiek op het oog. Vergeleken (29-10) met
      360-opnames (YouTube, "NEED FOR SPEED: CARBON | Xbox 360 Gameplay" van BenedictPlays,
      1080p): Career-races met de RX-8, cutscenes, race-intro. Zelfde belichting, bloom,
      motion blur, lakkleur en HUD-layout. De opname is ~10% helderder en het HUD-cyaan is er
      lichter (R 130 i.p.v. 76): kleurverschuiving van opname/YouTube, want de HUD-kleuren
      zijn vast. Geen reden om iets aan te passen; exacte vergelijking kan alleen met eigen
      opnames van dezelfde scène.*
- [x] **2. Remix (bestaande opties)**: resolutieschaal 2×/3×, anisotroop 16×, FSR/CAS,
      vsync; gebundeld in profiel "Remix".
      *Klaar (25-10): Remix = 2×, 16× AF, `fbo`, CAS (`present_effect = cas`, milde standaard-
      scherpte; extra via `present_cas_additional_sharpness`). Effect is subtiel omdat 2× op
      1440p al native is. Bouwnotities hieronder.
      Oorspronkelijke notitie: FSR/CAS vereist de experimentele build-optie
      `REXGLUE_ENABLE_FIDELITYFX` met `REXGLUE_FIDELITYFX_BACKEND=vk`, en de FidelityFX
      Vulkan-backend heeft de LunarG Vulkan SDK nodig (`vulkan-1.lib`). Installatie
      (`winget install KhronosGroup.VulkanSDK`, vraagt admin) is op 25-10 geannuleerd bij de
      UAC-prompt. Na een mislukte configure `CMAKE_GENERATOR_PLATFORM` uit de CMake-cache
      halen. Op een 1440p-scherm is 2× al native, dus CAS (verscherpen) is de enige echte winst.*
- [x] **3. 60 fps**: frame-cap van de game vinden en patchen; physics, AI en FMV's testen.
      *Klaar (24-10). Er is geen 30 fps-cap in de code: de game presenteert op elke vblank
      (60 Hz) en rekent met de klok; de 360 haalde 60 gewoon niet. Nieuwe SDK-cvar
      `guest_vblank_rate` bepaalt de cap: Origineel 30, Remix 60. Getest in een Quick Race:
      race-klok loopt exact realtime op 30, 60 en 120 fps, AI racet, auto rijdt normaal;
      FMV's blijven op hun eigen 30 fps met audio in sync.*

## Prestaties (meting 24-10, RTX 5080, Quick Race Main Street)

- **Bottleneck is de host-GPU in het nauwkeurige EDRAM-pad.** In de race zit de GPU op
  ~96% (Vulkan `fsi`) of ~98% (D3D12 `rov`) al bij 1× resolutie; ongeremd ~75–92 fps.
  Met `fbo` (host render targets): ~88 fps bij ~80%. De kosten schalen nauwelijks met
  resolutie (interlock-serialisatie, niet pixelaantal).
- Remix (2×, 60 fps cap) houdt 60 fps in de race, maar met `fsi` op 94–97% GPU (dipjes
  naar 56); met `fbo` op ~68%.
- CPU-profiel (eigen sampling-profiler): de game-threads staan ~1/3 te slapen/yielden en
  ~22% in de D3D-"wacht op GPU"-lus (`sub_826E0088`); ze wachten dus vooral op de GPU.
- Codegen-opties: `ctr/xer/cr/reserved/non_volatile_as_local` lijken te werken, maar maken de
  video's (FMV's) kapot: groene/paarse blokken (gezien 29-10; eerdere tests sloegen de video's over). Uit;
  `non_argument_as_local` laat de game bij het opstarten vastlopen (r11/r12 worden buiten de
  aanroepconventie gebruikt). Winst in de race klein en ruisig (−4…+8%) omdat de GPU de
  rem was; op 29-10 opnieuw gemeten (+1–2%), maar niet overgenomen vanwege de video's.
- Besluit (25-10): **Remix gebruikt `fbo`**, Origineel blijft `fsi`. Zij-aan-zij op 2560×1440
  (menu en race-start, zelfde toetsenreeks): auto, vloer en gebouwen gemiddeld < 1/255
  verschil; resterende verschillen kwamen door animatie en willekeurige tegenstanders. Geen
  banding in glow/neon. Remix-menu nu ~33% GPU i.p.v. ~53%.
- `fsi` vs `fbo` bij hoge snelheid (29-10): Quick Race-canyon (Knife's Edge) met vol gas, zelfde
  momenten (80–105 mph, bewegingsonscherpte, vonken): op het oog gelijk, gemiddeld 3/255 verschil
  (vooral tegenstander en vonken). Regen is in Quick Race niet te kiezen (geen weeroptie).
- Open: de interlock-shaders zelf optimaliseren (alleen nog relevant voor Origineel).

### Stretch goals

- [x] **4. Widescreen/ultrawide**: aspect ratio + FOV patchen, HUD-ankers, framebuffer
      vergroten. *Werkt (28-10) met `aspect_ratio` (21:9, 32:9, eigen B:H), in
      `nfsc/src/widescreen.cpp`:
      - Rendergrootte: `sub_8250B0D0` en `sub_82500168` zetten 1280×720 in 0x82C651E8/EC en
        0x82C651F0/F4; overschreven na beide.
      - Layout: `sub_824FFAB0` bouwt viewport- en tile-rechthoeken met x1 = 1280; verbreed.
        Daarmee vullen 3D en HUD de breedte, hor+ werkt vanzelf, HUD ankert aan de randen.
      - EDRAM: de hoofdscène gebruikt 4× MSAA-tiles van 1280×256 (precies 10 MiB); descriptors
        worden geregistreerd via `sub_82505998` (tabel 0x82D5B250, +36 = MSAA). Tiles die bij
        4× niet passen gaan naar 2× → geen banden; maximaal 2560 breed (32:9).
      - Video's: 16:9-materiaal werd uitgerekt; SDK-patch 0004 presenteert tijdens het spelen
        van een `.wmv` in `present_movie_aspect` (16:9).
      - Laadschermen (`Loading*.fng`) tekent de game over de volle breedte uitgerekt; zolang
        zo'n FE-pakket actief is presenteert de app op 16:9 (SDK-patch 0005), net als video's.
      Getest: intro-video's, titelscherm, hoofdmenu, race-intro en Quick Race (ook met Remix:
      60 fps, ~80% GPU). Op 21:9 nagelopen (28/29-10), alles correct (niet uitgerekt, HUD aan
      de randen, dialogen gecentreerd): My Cars, Challenge Series, Quick Race-kaart en -opties,
      autokeuze, crew, race-HUD met binnenspiegel, pauzemenu, Options, Statistics, Career-menu,
      aliasinvoer, autosave-dialogen, besturingsscherm, proloog, safehouse, wereldkaart,
      Customization (Performance, winkelwagen), free roam met SMS, pauzemenu en Photo Mode,
      laadschermen, canyon-race met eindscherm, Standings en Player Stats (na een verloren
      race, 29-10; een gewonnen race haalt de testroute zonder sturen niet). Splitscreen
      (Quick Race, Game Mode "Split Screen") vraagt om START op een tweede controller; niet
      getest.*
- [x] **5. 120/240 fps**: simulatie losmaken van de framerate (vaste tick + interpolatie).
      *Klaar (29-10): niet nodig, de simulatie rekent al met de klok. Origineel haalt op 120 Hz
      in races gemiddeld ~117 fps, Remix (nu standaard 120) 105–111; free roam vast 120. Open:
      de oorzaak van de Xid 13-crashes van vóór patch 0006–0008 is nooit gevonden (sindsdien
      niet meer gezien). Details hieronder.
      Verkenning (24-10): de simulatie is al tijdgebaseerd, dus interpolatie is
      waarschijnlijk niet nodig. `guest_vblank_rate=120` werkt: menu 120 fps, race 60–88 fps
      (prestatie is de grens) met realtime race-klok.
      Onderzoek 29-10 (`log_fps` toegevoegd, RTX 5080, 240 Hz-scherm):
      - Op 240 Hz loopt de race-klok exact realtime (12 s per 12 s). Menu ~122 fps: een frame
        van ~7 ms mist een vblank en wacht op de volgende (kwantisatie). Op 1000 Hz menu ~140.
      - Plafond onafhankelijk van cap, resolutie (1×/2×) en `fsi`/`fbo`: menu ~140, race
        60–110 (120 Hz-cap: gemiddeld 69–77, minimum ~45). Occlusion queries uit: geen effect.
      - GPU staat op 96% maar trekt ~100 W van 360 W; GPU-timestamps: in de race is de GPU
        de hele seconde bezig met onze command buffers (idle ~3 ms/s). Geen rekenwerk dus,
        maar serialisatie.
      - Oorzaak: de game schrijft vertexdata vlak voor elke draw; de SDK uploadt die pagina's
        per draw naar het shared-memory-buffer (~90.000 uploads/s, ~650 per menuframe, 1000
        per raceframe), en elke upload breekt de render pass en zet 2 barriers. Per frame
        ~585 render passes van 7–13 µs = ~70% van de GPU-tijd; copies en barriers samen ~25%.
      - Proef "upload-ahead" (bij een upload ook volgende ongeldige pagina's meenemen,
        256 pagina's): render passes en barriers gehalveerd, GPU-tijd per frame −16%, maar
        6× zoveel pagina's geüpload (de CPU schrijft ze nog) en meer paginafouten: netto geen
        winst. Beter idee: alleen pagina's meenemen die sinds de laatst gelezen ring-write
        pointer niet meer zijn beschreven (schrijf-volgnummer per pagina), of vooruitkijken
        in de PM4-ring naar de bereiken van komende draws. Diepe SDK-wijziging.
      - Stabiliteit: 4 van ~15 runs op 240/1000 Hz eindigden in de race of bij het laden
        ervan met NVIDIA Xid 13 "SKEDCHECK36_DEPENDENCE_COUNTER_UNDERFLOW" (device lost,
        exit 0xC0000409); 3 runs op 120 Hz en eerdere dagen op 30/60 nooit. Validatielagen:
        geen fouten. Oorzaak nog onbekend.
      Vervolg 29-10:
      - Let op: de metingen van 28/29-10 hierboven zijn met een release-build zonder
        optimalisatie gedaan (een mislukte configure had `CMAKE_CXX_FLAGS_RELEASE` leeggemaakt;
        de game-code draaide op `-O0`). Hersteld; nu weer `-O3`.
      - `clear_memory_page_state=false` en barriers zonder fragment-stage: geen effect.
      - SDK-patch 0006 "upload hoisting": uploads tijdens een render pass worden verzameld in
        een slot dat vóór die render pass is opgenomen (één barrier + copies + barrier), tenzij
        een draw in de pass de pagina's al las (bitset per pagina; dan de oude route). In de
        race ~95% van de ~90.000 uploads/s verplaatst; GPU 93% → ~50%.
      - Resultaat (`-O3`, Quick Race, wisselend per race door de AI): 120 Hz gemiddeld 78–90,
        minimum ~65–71 (zonder 0006: 72, minimum 53); 240 Hz gemiddeld 95–101, minimum 62–70;
        menu op 240 ~140. Nu CPU-gebonden: de twee game-threads (render en een tweede) zitten op
        ~98%, de GPU-thread op ~57%; ~10–15k schrijffouten/s op beschermde pagina's.
      - Stabiliteit: 5 runs (2× 120, 3× 240) zonder Xid 13.
      - CPU-kant (29-10, benchmark: Quick Race zonder gas op 1000 Hz, menu-mediaan stabiel
        ±1%, race ±7%): codegen-opties `ctr/xer/cr/reserved/non_volatile_as_local`: menu 172 →
        175, race 110 → 115. Weer uitgezet: ze maken de video's kapot (de cijfers hieronder zijn
        nog met de opties gemeten, dus ~1–2% te hoog).
        Upload-ahead opnieuw geprobeerd (16/64 pagina's): menu 3–5% trager, race niet beter.
      - Profiel (`-O3`, PDB's via `-Wl,/DEBUG`): game-thread slaapt ~75%, render-thread wacht
        ~57% in de GPU-wachtlus `sub_826E0088`, GPU-thread (command processor) ~80% bezig:
        ~15% `NtProtectVirtualMemory` (pagina's beschermen na elke upload, ~90.000/s), ~15%
        driver, de rest PM4-verwerking verspreid. De command processor is nu de rem.
      - SDK-patch 0007 "hot pages": pagina's die 3 frames op rij geüpload worden, worden niet
        meer beschermd maar bij elke aanvraag vergeleken met een schaduwkopie (~2000–6500
        pagina's hot; van ~1 miljoen aangevraagde ongeldige pagina's/s worden er ~70–110k echt
        geüpload). Nooit hot: pagina's met een watch (texture cache; een nieuwe watch maakt
        ze weer normaal en beschermd) en GPU-geschreven pagina's; wijzigingen gaan wel naar de
        global watches (scaled resolve). Na 120 frames ongewijzigd weer normaal.
      - `clear_memory_page_state=false` (SDK-standaard true, workaround voor andere games: alle
        CPU-pagina's elk frame ongeldig) nu in beide profielen.
      - Benchmark (menu-mediaan, 1000 Hz): 174,7 → 180,7 (clear uit) → 194,7 (hot pages) →
        208,5 (beide, +19%). Races met gas: 120 Hz gemiddeld ~117 (minimum 81–93), 240 Hz
        124–128 (minimum 86–97), menu op 240 ~174; GPU ~50%. Beeld gecontroleerd (Origineel
        en Remix: menu's, kaart, intro, race); witte flits aan het eind van de race-intro zit
        ook zonder hot pages. 4 runs op 120/240 zonder Xid 13.
      - Career (savegame, 120 Hz): dezelfde Career-race (Main Street, RX-8, met crash) werd met
        en zonder hot pages vrijwel frame voor frame gelijk afgespeeld: zonder 82,3 fps gemiddeld
        (minimum 57), met 97,7 (minimum 67), beeld gelijk. Free roam zelf niet opnieuw gereden:
        de route erheen hangt af van laadtijden (Space in de Career-hub opent soms free roam,
        soms de wereldkaart met een race).
      - Free roam (Career-hub → FREE ROAM, rondrijden door Historic Chinatown en een tunnel):
        120 fps vast (minimum 117), beeld goed. Opstartvideo's weer goed na het terugdraaien van
        de codegen-opties.
      - Remix-profiel nu op 120 fps (was 60): races gemiddeld 105–111 (minimum 62–82) bij
        ~45–50% GPU; met 21:9 gemiddeld 117 (minimum 78); video's goed.
      - Upstream (29-10): 0006 bestond al als open PR rexglue/rexglue-sdk#536 (zelfde ontwerp,
        voor MoltenVK); daar onze NVIDIA-cijfers als reactie gezet. Hot pages (0007) aangeboden:
        issue #548, PR #549 (los gemeten met SDK-standaard: menu 163 → 190, race 87 → 147).
        Fix #535 overgenomen als patch 0008. Op 30-10 ook 0001 (GapFill na `bctr`, issue #552,
        PR #554: op `development` 72.088 → 72.847 functies, `sub_824DA838` ontbrak) en 0002
        (`guest_vblank_rate`, #553 / #555) aangeboden.
      - Review (30-10, review-agent) van #549/#554/#555, verwerkt als tweede commit per PR en in
        de lokale patches: hot pages die niet meer worden opgevraagd gaan na 120 frames terug
        (bleven eerst voor altijd hot en vulden de limiet), limiet in bytes (64 MB), beveiligen
        per reeks pagina's, `shared_memory_hot_pages` standaard uit (alleen op Windows/Vulkan
        getest; ons profiel zet het aan); `guest_vblank_rate` begrensd op 1–1000 (commandoregel
        en NaN omzeilden de range) en geen vblank-salvo bij wisselen; GapFill ontdekt ook de
        aanroepdoelen van gap-functies en probeert elke functie één keer (NFSC-code
        byte-identiek). Getest: canyon-race Remix op 120 Hz met hot pages 117–120 fps, zonder
        97–119; `--guest_vblank_rate=100000` geeft ~200 fps in het menu zonder vastlopen.
        Mergen kan alleen een rexglue-maintainer.*

### Bewust niet

- **DLSS**: vereist motion vectors, depth en jitter die de engine niet levert. Interne
  supersampling via de resolutieschaal is op moderne GPU's ruim snel genoeg en trouwer.

## Wensen

- [x] **Menu-optie "Exit to desktop"** in het hoofdmenu (gevraagd 25-10, klaar 25-10).
      `nfsc/src/exit_option.cpp`: hooks op de menu-opbouw (`sub_82642DB0`), add-option
      (`sub_82313658`), de taal-lookup (`sub_8231F7B8`, eigen label "EXIT TO DESKTOP") en
      option React (`sub_8230EE18`, ID 10 sluit de game via dezelfde route als Alt+F4).
      Herkend aan het eigen label: ID 10 is in het pauzemenu PHOTO MODE (die sloot eerst de
      game af, gevonden en opgelost 29-10). In het pauzemenu niet nodig: daar staat al "terug
      naar het hoofdmenu".
- [x] **Remix en opties in de game i.p.v. een .bat** (gevraagd 31-10, klaar 31-10). Menu-optie "PC SETTINGS" (ID 11, eigen label; `exit_option.cpp` heet
      nu `main_menu.cpp`) en `F1` openen een eigen ImGui-venster (`settings_window.cpp`):
      profiel, fps-limiet, beeldverhouding, volledig scherm/venster, en onder Advanced
      resolutieschaal, CAS, anisotrope filtering en Vulkan/D3D12. "Profile (...)" = waarde van
      het profiel. Apply zet alleen de gewijzigde sleutels in de root van `nfsc.toml` (rest en
      commentaar blijven staan, anders dan "Save to config" in F4 die alles herschrijft), past
      live-opties direct toe en herstart de game bij `*`-opties: het nieuwe proces start
      meteen (zonder de gewijzigde `--opties` van de oude command line) en wacht via
      `NFSC_WAIT_FOR_PID` tot het oude weg is. `atexit` werkt niet: de SDK sluit af met
      `std::_Exit(0)` (`ReXApp::OnClosing`).
      Controller/toetsenbord: de SDK-invoer kan niet tegelijk vanuit de UI-thread gelezen
      worden (`InputSystem::RefreshDevices` bouwt de apparatenlijst per aanroep opnieuw op),
      daarom pakt een hook op de XInputGetState-wrapper van de game (`sub_82941FE8`) de
      padstand af zolang het venster open is en krijgt de game een losgelaten pad. Knoppen die
      bij openen of sluiten nog ingedrukt zijn, bereiken het venster resp. de game niet.
      `Play (Remix).bat` is uit het releasepakket.
      Getest (toetsenbord, 1440p): menu-item past tussen OPTIONS en EXIT TO DESKTOP, F1 en
      Backspace openen/sluiten zonder dat het spelmenu reageert, 60 fps live toegepast,
      Remix en terug naar Original met herstart (nieuw proces 0,19 s na het oude, sleutels
      verdwijnen weer uit `nfsc.toml`), venster/volledig scherm live. Tekst 3x bij 1440p,
      1x in een venster van 1280x720. Apply is breder dan Close, anders landt de focus vanaf
      de Advanced-balk op Close. Niet getest: een echte controller (zelfde hook-pad als het
      toetsenbord via mnk).

- [x] **Pakket 1 uit de code-analyse van 5-11** (klaar 5-11).
      - *Frame pacing:* de fps-limiet is een vrijlopende timer, de present mailbox. Op 144 Hz
        toont 120 fps elk vijfde beeld dubbel en duurt een beeld bij 30 fps afwisselend 4 en 5
        refreshes; op onze 240 Hz niet te zien. Nieuwe `frame_rate_limit` (`monitor` of een
        getal): Remix staat op `monitor`, met de exacte verversing via `QueryDisplayConfig` (een
        hele deling boven 165 Hz, dus 240 → 120). Een eigen `guest_vblank_rate` gaat nog steeds
        voor en verdwijnt zodra je de limiet in PC SETTINGS wijzigt.
      - *Volgt het scherm:* `aspect_ratio` staat standaard op `auto`, ook bij Original (op
        16:9-schermen verandert er niets); Remix kiest zijn resolutieschaal (1x-3x) op de
        schermhoogte.
      - *Portable (issue #1):* `portable = true` of Save location in PC SETTINGS zet alles in
        `userdata` naast de exe en kopieert de eerste keer savegames en cache mee. De SDK leest
        de paden vóór `nfsc.toml`; `ConfigureDataPaths` laadt de config daarom eerder, zodat ook
        `cache_root` en `user_data_root` daar werken. De shadercache verhuist standaard van
        Documenten (vaak OneDrive) naar `%LOCALAPPDATA%\nfsc\cache`; een bestaande cache gaat
        mee. De haperingen uit issue #1 komen waarschijnlijk niet van de schijf (wegschrijven
        loopt op een eigen thread) maar van nieuwe shaders; niet gemeten.
      - *Crashrapport:* `crash_report.cpp` schrijft bij een onafgehandelde exceptie of abort een
        dump (`MiniDumpNormal`: stacks en modules, geen guest-geheugen) naar `logs` en toont een
        melding. `--test_crash=1` (geheugenfout) of `2` (abort) crasht expres. `__fastfail` is niet op te vangen.
      - *PC SETTINGS:* mislukt opslaan blijft nu in beeld staan met een melding, zonder herstart.
      Getest (toetsenbord, 2560x1440, 239,97 Hz): monitor exact herkend, cache verhuisd (153
      pipelines geladen), Remix kiest 2x en 120 fps (240/2), `guest_vblank_rate = 60` blijft werken
      en verdwijnt bij wijzigen, live 30 en terug naar Profile, portable aan via het venster
      (herstart, savegame en cache gekopieerd, 234 pipelines geladen), crash en abort (dump van
      ~265 KB, melding, log), alleen-lezen `nfsc.toml` (melding, geen herstart). Niet getest: een
      echte 144 Hz- of ultrawide-monitor (het effect op frame pacing en `aspect_ratio = auto` buiten
      16:9), `__fastfail`, een echte controller.
      Tweede scherm (5-11, 2560x1440, 143,97 Hz, `--monitor=2`): exact herkend, Monitor geeft
      144 fps in het menu. Race (Quick Race, gas, 45 s): met Monitor gemiddeld 113,5 (minimum
      76,5), met `frame_rate_limit=120` 117,2 (minimum 84,2): de CPU haalt die 144 in een race niet,
      en het verschil kan ook aan de AI liggen. Effect op het oog nog niet beoordeeld.
      Niet-bestaand monitornummer viel eerst terug op 1080p/60; nu het hoofdscherm, net als de SDK.
- [x] **Pakket 2 uit de code-analyse** (klaar 5-11).
      - *Pauze:* PC SETTINGS openen en focusverlies sturen de notificatie die de Xbox-gids stuurt
        (XN_SYS_UI, 0x9): de game toont zijn eigen PAUSE-scherm in races en gaat bij "uit" vanzelf
        verder. Geen reverse-engineering nodig. Tijdens die pauze leest de game de pad niet, dus het
        venster leest hem zelf (`pad.cpp`, SDK-patch 0010: mutex in `InputSystem`). Filmpjes vóór de
        race pauzeren niet. `pause_in_background` (standaard aan) blokkeert ook de pad op de
        achtergrond. "Apply and restart" waarschuwt voor niet-opgeslagen voortgang.
      - *Intro's overslaan:* `skip_intro` (Remix aan, Original uit) drukt Start in pulsen tot de
        menu-opbouw (`sub_82642DB0`). Hoofdmenu in 17 s zonder toets (was ~30 s met de hand).
        Nieuwe speler: "Create a new alias?" blijft staan, Start kiest daar niets; elke echte toets
        stopt de pulsen, en na 60 s stoppen ze sowieso.
      - *Online:* CUSTOM MATCH (label BD84501E, id 5) en QUICK MATCH (CA4CF300, id 4) gaven alleen
        "Cannot connect to Xbox Live!" en worden niet meer toegevoegd.
      - *Toetsen:* "Keyboard controls" in PC SETTINGS, voor de 14 meest gebruikte `keybind_*`-cvars.
        Een nieuwe toets vervangt alle eerdere (ook `Semicolon,Space`), dubbele toetsen krijgen een
        melding, "Reset keys" zet ze terug en de regels verdwijnen weer uit `nfsc.toml`.

## Release v0.75 (31-10)

- Eerste publieke testversie, zonder gamebestanden: spelers kiezen bij de eerste start hun eigen
  ISO of uitgepakte map (onthouden in `Documents\nfsc\game_path.txt`; ook `game`-map of `.iso`
  naast de exe). SDK-patch 0009 laat de runtime een ISO direct mounten.
- Alleen de Collector's Edition werkt (de hercompileerde code hoort bij die ene `default.xex`):
  de exe controleert title-ID 454107EC, versie 0.0.0.7 en de eerste pagina-digest van de XEX
  en geeft anders een duidelijke melding (`--skip_edition_check` voor wie het toch wil).
- Engelse README, BSD-3-licentie, release-notes, `tools\package-release.ps1` (zip met exe, DLL's,
  licentieteksten van de SDK en third-party). Logs alleen lokaal.
- Getest met het pakket in een lege map en lege gebruikersmap: kiesvenster en annuleren, `game`-
  map naast de exe (onthouden, editiecontrole, venstertitel, nieuwe speler krijgt "Create a new
  alias?"), en starten vanaf de ISO (video's, menu, 30 fps). Niet getest: een andere editie
  (melding), en een pad kiezen in het venster zelf (tekst invoeren via toetsen kwam niet aan).

## Release v0.751 (31-10)

- PC SETTINGS in de game (zie Wensen) in plaats van `Play (Remix).bat`. Zip van 25,9 MB,
  rooktest met de exe uit het pakket en een lege gebruikersmap: titel "v0.751", F1 opent het
  venster. Release-notes in `docs/release-notes-v0.751.md`.

## Release v0.752 (15-11)

- Pakket 1 en 2 (zie Wensen), nog op SDK v0.10; de overstap naar v0.11.0 volgt apart. Gericht
  op issue #1 (portable shadercache) en issue #2 (schokkerig bij 120 fps: de vaste 120 van Remix
  past niet in elk scherm). Het pakketscript is nu Python (`tools/package-release.py`).

## Release v0.76: SDK v0.11.0 (17-11)

- Uitgebracht als v0.76 (pre-release), met release-notes in `docs/release-notes-v0.76.md`.
  Rooktest met de zip in een lege map (portable): titel v0.76, oude shadercache één keer
  opgeruimd, hoofdmenu, geen foutregels.

- Overgestapt van ReXGlue SDK v0.10 naar v0.11.0 (1001 commits: nieuwe app-laag
  `rex::app::TitleApp`, instellingenregister met scopes en lagen, ~20 module-DLL's, Direct3D 12
  standaard op Windows, geen FidelityFX meer). Bouwen vraagt de VMA-header uit de Vulkan SDK.
- Onze code omgebouwd: `main.cpp` (app), `settings.cpp` (scope `nfsc`, oude namen als alias),
  profielen in de titellaag (wat de speler zet wint altijd), paden (savegames blijven in
  `Documents\nfsc`; v0.11 zou een map `user` naast de exe nemen), F1/F11 als instelbare toetsen
  (`ui.bind.pc_settings`, `ui.bind.fullscreen`), crashdumps naast het crashrapport van de SDK,
  herstart via `rex::app::RequestRestart`. Codegen vindt alle functies zonder handmatige lijst.
- SDK-patches van 10 naar 3 (zie `docs/DEVELOPMENT.nl.md`): ISO als spelmap, upload hoisting met
  de transfer-pass-fix, en `gpu.xenos.present_aspect`. Video's herkent de app nu aan het
  FE-pakket `FEAnyMovie.fng`, net als laadschermen; die blijven 16:9 op ultrawide (getest 21:9 en
  32:9). Een andere fps-limiet werkt pas na een herstart (`ui.video_mode_refresh_rate`).
- Hoofdmenu, Remix, limiet 240, RTX 5080 (2560x1440): v0.752 167 fps, v0.11 kaal 151, v0.11
  met hoisting 188–196. Races: één bruikbare ronde per variant (103 tegen 115 fps zonder
  hoisting); de getimede Quick Race-route was te onbetrouwbaar (vastgelopen menu's, crashes
  tegen de muur, PAUSE na focusverlies), dus geen racecijfers met hoisting.
- PC SETTINGS: bij het openen had geen item de focus en kwam Space dubbel binnen (toets én
  A-knop via mnk). Nu focus op het eerste item een frame na openen, en ImGui-toetsenbordnavigatie
  uit zolang het venster open is (het toetsenbord bedient het als pad).
- Getest (toetsenbord, testmappen): ISO, savegame van v0.10, hoofdmenu, Quick Race, F1, F11,
  Apply and restart (profiel, oude `profile`-regel opgeruimd), intro en laadschermen op 21:9/32:9.
  Niet getest: controller, Career verder dan het menu, D3D12, een pakket op een andere pc.

## Release v0.77: SDK v0.15.0 (in voorbereiding, 14-12)

- Overgestapt van ReXGlue SDK v0.11.0 naar v0.15.0 (v0.12–v0.15, ~1000 commits: modules,
  lagen in het bestandssysteem, varianten, veel GPU- en kernelfixes, FSI-shaders per draw
  gespecialiseerd). Voor ons project alleen `GetRecompiledModule()` in `main.cpp`,
  `kRequiresRestart` en de versie-eis; oude instellingsnamen werken nog (de SDK houdt zijn
  aliassen). Bouwen vraagt geen Vulkan SDK meer; wel Clang 22+.
- SDK-patches van 3 naar 2: ISO als spelmap en `present_aspect` zitten upstream; upload
  hoisting blijft (#536 is upstream gesloten zonder merge), en er is een nieuwe XMA-patch (zie
  hieronder).
- Fps-limiet via `gpu.vblank_rate` (onze #555, upstream sinds v0.12): wisselen in PC SETTINGS
  werkt meteen, zonder herstart.
- Meldingen van spelers via RecompLauncher (zonder logs; die zijn alleen met een
  ontwikkelaarsaccount te zien):
  - *Bevriest bij wisselen naar een ander scherm, speelt niet met een ander venster open*
    (v0.76, RTX 2080 Ti): kwam door onze pauze bij focusverlies. Nu standaard: doorspelen, met
    de controller ook als een ander venster actief is (`hid.background_input`); pauzeren is een
    keuze in PC SETTINGS (*When another window is active*).
  - *Sluit af* (v0.751, laptop met GTX 1650): de SDK kiest een Vulkan-GPU alleen op functies,
    dus op een laptop kon de Intel-chip winnen. De app kiest nu de losse videokaart
    (`gpu.vulkan.device`, alleen als de speler niets koos) en logt alle GPU's. Of dit die crash
    was, weten we niet zonder log.
  - *Niet boven 40–50 fps* (v0.76, RTX 5070) en *haperingen/traag* (v0.751, twee AMD-kaarten):
    niet te verklaren zonder log. Wel: v0.15 brengt veel snelheidswinst in de GPU-emulatie, en
    elke log begint nu met één regel met versie, profiel, renderpad, schaal, fps-limiet,
    monitor en of RecompLauncher de game startte.
- RecompLauncher: `recomplauncher.json` in de release (ISO of map kiezen, controle op title-ID
  454107EC, `--game_data_root={input:game}`, saves in `{data}/user`). Onder de launcher schrijft
  de game alleen nog in zijn eigen map en `recompdata` (hun regel); savegames van buiten de
  launcher kopieert de speler zelf (staat in de README). De zip heet nu `...-Windows-x64.zip`.
- Alleen nog Vulkan (Martin, 14-12): de keuze Direct3D 12 is uit PC SETTINGS en de README;
  `gpu.driver` staat op de lock-laag op `vulkan`, ook als `nfsc.toml` nog `d3d12` heeft. Wat we
  niet testen, bieden we niet aan.
- Tijdelijke debuglogging in PC SETTINGS (`nfsc-debug`, sinds v0.76 bij elke knopwijziging)
  verwijderd.
- Testronde 14-12 (RTX 5080, 240 Hz-scherm, release -O3):
  - Opstarten zonder input: EA, EA HD en intro-video schoon (geen groen-paarse blokken).
  - **Gevonden en opgelost: elke race bleef hangen na het laadscherm** (Original en Remix, met
    en zonder hoisting). Oorzaak: upstream #738 in de XMA-decoder (zie DEVELOPMENT, patch
    0002). Gevonden met een linker-map en een sampler op de draaiende threads: een audiothread
    bleef in `sub_826B52A0` (`XMAIsInputBuffer0Valid`) hangen. Met de patch start de canyon-race
    in beide profielen en loopt hij tot het eindscherm.
  - **Gevonden en opgelost: F1 (PC SETTINGS) liet de game vastlopen** (deadlock tussen UI-thread
    en invoersysteem, nieuw in v0.15).
  - PC SETTINGS: openen met F1 en navigeren werkt; fps-limiet live van 120 naar 60 binnen een
    seconde; Apply schrijft alleen `nfsc.frame_rate_limit` in `nfsc.toml` (geen
    `gpu.vblank_rate`/`present_aspect`), en na een herstart staat hij er nog.
  - Ander venster actief tijdens een race: standaard loopt de race door; met
    `pause_in_background` verschijnt het PAUSE-scherm en gaat de race daarna verder. De log
    meldt nu "window in the background" / "in front again".
  - GPU-keuze: de log toont "0: RTX 5080 (dedicated), 1: AMD Radeon (integrated)" en kiest 0.
  - Hoofdmenu, Remix, zonder limiet: v0.77 316 fps, v0.76 218 fps (v0.76 kan niet boven 240).
    Op v0.15 met/zonder hoisting eerder vandaag: 317 tegen 245.
  - Niet getest: een echte controller in PC SETTINGS en op de achtergrond, Career/free roam,
    split screen, AMD/Intel, en luisteren naar het geluid (de XMA-patch raakt het
    geluid: een luistertest is nodig).
- Nog te doen: luistertest, pakket en rooktest, PR.

## Onderzocht

- **"Vlekjes" op het eindscherm** (29-10, opgelost 30-10): geen renderfout maar een fout in onze
  screenshots. GDI+ (`Graphics.CopyFromScreen`) gebruikt intern de kleur 0x0D0B0C als markering
  en maakt pixels met precies die kleur zwart (in een 32-bit ARGB-bitmap ook transparant, in een
  viewer met witte achtergrond dus witte vlekken). Het donkere eindscherm heeft veel pixels van
  ongeveer die kleur, vandaar de randjes. Bewezen met een kale GDI-`BitBlt` op hetzelfde moment:
  daar staat gewoon RGB (13,11,12). Onderweg nagelopen met een tijdelijke draw-log en
  resolve-dumps: de frontbuffer van de game en de swap-textuur zijn schoon. Screenshots voortaan
  met kale GDI (`BitBlt` in een DIB).
- **"Texture fetch constant has invalid type"** (~500 waarschuwingen per race-intro, 25-10):
  de game samplet tijdens de intro-cutscene een texture-slot zonder texture (type invalid,
  basisadres 0, afmeting 0). Xenia's standaard (slot negeren) geeft geen zichtbare fout;
  `gpu_allow_invalid_fetch_constants=true` onderdrukt de waarschuwingen maar zou geheugen op
  adres 0 als texture lezen. Standaard gelaten; onschuldig.

## Backlog

- [ ] **Controllers en splitscreen testen** (op de backlog gezet 15-11). Xbox- en PS5-controller
      tegelijk (SDL: eerst verbonden = speler 1, het toetsenbord hoort bij speler 1). Splitscreen
      (Quick Race, Game Mode "Split Screen") vraagt START op de tweede controller; dat moet Martin
      indrukken. Nalopen: sturen, trillen, knoppen, widescreen en HUD met twee beelden, fps.
      Bekend: `pad.cpp` blokkeert alleen speler 1 tijdens PC SETTINGS en op de achtergrond, en
      PC SETTINGS luistert alleen naar speler 1.

- [ ] **Hot pages op SDK v0.11/v0.15** (17-11). De overgezette versie van v0.10-patch 0007 maakte
      het menu traag (~30 fps, frames van 550 ms); weggelaten. Uitzoeken waarom (mogelijk de
      globale watches per pagina) en of het naast hoisting nog iets oplevert.
- [ ] **Betrouwbare racemeting.** Een route die niet op tijd maar op beeld of log wacht, of
      een meting door een mens, om v0.11 met hoisting in races te vergelijken.
- [ ] **Verscherping in Remix.** FidelityFX (CAS) zit niet meer in SDK v0.11. Beslissen of de
      CAS-shader als eigen patch terug moet; eerst Remix zonder CAS bekijken.

## Open problemen

- Career: met een savegame getest tot de eerste Career-race (Main Street, RX-8), de Career-hub,
  wereldkaart, safehouse en free roam. Verder in de verhaallijn (gebieden veroveren, crew,
  canyon-duels) nog niet: daarvoor moeten races gewonnen worden, wat de testroutes (toetsen
  zonder sturen) niet kunnen. Savegames werken (alias en autosave in `Documents\nfsc`).
