# Infinity

A clean source rebuild of **Infinity 1.1** (`Infinity.exe`), reconstructed from the original binary:
its Ghidra pseudocode, strings, fonts, icon and shaders. The work.ink time key is removed - every macro is
unlocked, and the app never contacts a server.

![Editing](docs/screenshots/01_editing.png)

## Features

The macro engine and every screen of the original app are rebuilt:

| Page | Macros |
| --- | --- |
| **Editing** | Drag edit, Single edit, Double edit, Simple edit, Quick reset, Edit assist |
| **Building** | Instant build, Prefire, Wall Retake |
| **Movement** | Click sprint, Zenn Mantle, Crouch Peek, Anti Aim |
| **Utility** | Weapon Pullout, Quick Fire, Fast Heal, Pickup, Own Combo (record + playback) |
| **Aim** | Dynamic sensitivity (calibration steps, DPI, full turn, finder key) |
| **Keys** | 31 key binds + the menu key, grouped as *Your keys*, *Macro keys*, *Aim and look* |
| **Colours** | Accent colour, 14 background effects, effect level/speed, glass, scale, reduced motion |
| **Profiles** | Create, rename, delete, switch, copy/import share codes (`profiles/<Name>.json`) |
| **Visuals over the game** | Watermark, active macro list, keys, mouse, ribbon + shared look |
| **Settings** | Sound, hide from captures/taskbar, reduced motion, *In games only* gate, menu key, tutorial |
| **Tutorial** | 6-step first-run wizard with key capture and macro picking |

- Single instance (`Local\MacrosImGui`), window class `InfiniteMacro`, title `Infinity`.
- Direct3D 11 + DirectComposition swap chain (with an hwnd swap-chain fallback) and Dear ImGui 1.93.2 WIP.
- Background shader: the **exact shader from the binary** (`FX 1..14`, default `FX == 8` "infinity").
- Inter Regular/Medium embedded as resources (RCDATA 101/102), same as the original.
- Master toggle (default `F8`), panic `F12`, menu key (default `Insert`), low-level hooks with `"MACR"` extra-info tag.
- The HUD window turns into a click-through overlay when the menu is closed (composition mode).

## Key system removed

The original app checked a work.ink key (`GET https://work.ink/_api/v2/token/isValid/<uuid>`), stored a DPAPI
`hoursKey` in `Macros.json`, and had a "Your time" panel, time-left row and key toasts. In this rebuild all of
that is gone:

- no WinHTTP code, no DPAPI key, no `hoursKey` in `Macros.json`;
- no time panel, no key gate - the menu is always unlocked and starts on the Editing page;
- `--selftest` includes `macros run without time`, and the app runs fully offline.

## Screenshots (built on GitHub Actions, windows-latest)

| | |
| --- | --- |
| ![Building](docs/screenshots/02_building.png) | ![Movement](docs/screenshots/03_movement.png) |
| ![Utility](docs/screenshots/04_utility.png) | ![Aim](docs/screenshots/05_aim.png) |
| ![Keys](docs/screenshots/06_keys.png) | ![Colours](docs/screenshots/07_colours.png) |
| ![Profiles](docs/screenshots/08_profiles.png) | ![Visuals](docs/screenshots/09_visuals.png) |
| ![Settings](docs/screenshots/10_settings.png) | ![Search](docs/screenshots/11_search.png) |
| ![Tutorial](docs/screenshots/12_tutorial_welcome.png) | ![Tutorial keys](docs/screenshots/13_tutorial_keys.png) |
| ![Tutorial macros](docs/screenshots/14_tutorial_macros.png) | ![HUD](docs/screenshots/hud.png) |

Every screenshot is rendered by `Infinity.exe --screenshots <dir>` (offscreen D3D11/WARP + WIC PNG) inside the
`Build Windows` workflow and committed back to `docs/screenshots/`.

## Build (Windows)

Requirements: Windows 10/11 x64, Visual Studio 2022 (Desktop C++ workload), CMake 3.24+, Git, PowerShell.
CMake fetches Dear ImGui (pinned commit `34e18a4`, version `1.93.2 WIP`) and nlohmann/json 3.12.0.

```powershell
pwsh tools/fetch-assets.ps1                       # Inter Regular/Medium fonts + app.ico
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
.\build\Release\Infinity.exe --selftest           # engine/config self-test
.\build\Release\Infinity.exe --screenshots out    # optional: offscreen PNGs
.\build\Release\Infinity.exe
```

Or just push to `main`: `.github/workflows/build.yml` builds on `windows-latest`, runs the self-test, renders the
screenshots, uploads `Infinity.exe` as an artifact and commits the PNGs.

## Files

| File | Purpose |
| --- | --- |
| `Macros.json` | app-wide settings next to the exe (`accent`, `effect`, `scale`, `tutorial`, `menuKey`, `visuals`, `window`, ...) |
| `profiles/<Name>.json` | one profile: `features`, `keys`, `gate`, `combo`, `tuning`, `aim` |
| `src/main.cpp` | `WinMain`, window, main loop, overlay window mode |
| `src/app.h` | shared data model |
| `src/keys.cpp` | 31 binds, key codes (scan code or 0x100, mouse 0x201..0x205), display names |
| `src/features.cpp` | feature + setting registry with the original titles, descriptions and ranges |
| `src/config.cpp` | `Macros.json` + profiles, atomic writes, share codes |
| `src/engine.cpp` | low-level hooks, `SendInput`, timed macro jobs, combo recorder, sound |
| `src/gfx.cpp` | D3D11/DComp renderer, original background shader, WIC PNG capture |
| `src/ui.cpp`, `src/ui_pages.cpp` | theme, custom-drawn widgets, pages, tutorial |
| `src/hud.cpp` | *Visuals over the game* |
| `src/capture.cpp` | `--screenshots` harness and `--selftest` |
| `src/assets/shaders/*.hlsl` | the shaders extracted from the binary (background, blur, glass, ui_geometry) |

## Default keys

`Edit C` - `Select E` - `Reset RMB` - `Pickaxe 1` - `Toggle F8` - `Wall Q` - `Stairs E` - `Floor F` - `Cone V` -
`Place LMB` - `Sprint LShift` - `Prefire F4` - `Retake F5` - `Mantle F6` - `QuickFire F7` - `Heal F9` -
`Pickup F10` - `Fire LMB` - `Shotgun 2` - `HealSlot 5` - `Jump Space` - `Crouch LCtrl` - `Interact G` -
`TurnKey F11` - `Look LAlt` - `QuickReset F3` - `Open menu Insert` - Single/Double/Simple edit and Own combo are unbound
and fall back to the Edit key (edit modes) until you give them their own key.

## Known differences from the original

This is a reconstruction from the binary, not the original source drop. The UI, strings, features, settings,
palette, fonts, shader and file formats follow the binary, with these limits:

- **Glass/blur passes**: the original composites panels with GPU glass/geometry passes (`glass_a`, `glass_b`,
  `blur`, `ui_geometry` are included untouched in `src/assets/shaders/`). The rebuilt UI paints panels with
  rounded ImGui draw commands over the original background shader, so the glass look is close but not pixel-exact.
- **Edit assist**: all settings and the *During drag edit* panel are present; the screen-vision part (finding
  tiles and scaling mouse movement towards them) is not implemented in this rebuild.
- **Dynamic sensitivity**: the page, settings, capture of the aim/finder keys and the mouse scaling while the
  aim key is held are implemented; the two-minute measurement calibration is UI only.
- **Visuals over the game**: all five parts, styles and look settings are implemented; free placement of
  parts on screen ("arrange") is not.
- **Own Combo**: record + playback are implemented; the share format for exported combos is simplified.
- Share codes use the `infinity-profile:` + base64url format of this rebuild.

## Credits

Rebuilt from `Infinity.exe` 1.1 by testmann677-droid. Third-party: Dear ImGui (MIT, ocornut), nlohmann/json (MIT),
Inter (SIL OFL 1.1, rsms).
