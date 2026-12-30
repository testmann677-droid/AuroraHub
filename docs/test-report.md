# Infinity desktop test report

Run: 2026-12-30 07:20:57 (runner local time) on `runnervm8z2it` — Windows session 2, screen 1024x768, window 888x592 at (40, 60).

How this ran: `Infinity.exe --desktop-test <docs>` was started as a normal window on the Windows desktop. Screenshots are full-screen captures of the whole monitor (GDI BitBlt of the screen, no crop, wallpaper visible around the window), saved to `docs/screenshots/`. Macro triggers were sent as real OS input (`SendInput`, TEST tag) and accepted by the real low-level hooks; each macro output was sent with real `SendInput` (MACR tag) and recorded from the send path.

## Macros: 19 of 19 passed

| Macro | Result | Observed |
|---|---|---|
| Drag edit | PASS | Edit key C sent: Select (O) output saw 1 down, 1 up. |
| Single edit | PASS | Edit key C tapped: Edit (C) 2 down/2 up, Select (O) 1 down/1 up. |
| Double edit | PASS | Edit key C held 350 ms: Edit (C) 11 down, Select (O) 5 down. Output trace: 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+  |
| Simple edit | PASS | Edit key C held 130 ms: Edit (C) 4 down. |
| Quick reset | PASS | Quick reset key F3 tapped: Edit (C) 2 down, Reset (RMB) 1 down/1 up. |
| Edit assist | PASS | Drag edit key C held over a blue 96x96 test tile at (300,300): tile finder saw 3 tile(s); 3 real moves of -8,0 px toward the tile gave 3 scaled mouse moves, last -9,0 -> -12,0 px (scale 135 %, boost 35 %); 2 moves away and 1 after release gave 0 and 0 scaled moves. Output trace: 18+ 2FE+ 2FE+ 2FE+ 18-  [dbg run=1 dragOn=1 edit=0x2E cap=-1 rec=0 send=1 fgOwn=0 trig=1 erec=0 edrag=1 jobs=0 q=0] |
| Instant build | PASS | Wall key Q held until Place went down: Place (LMB) 1 down/1 up. [dbg run=1 on=1 wall=0x10 place=0x201 pieceWall=1 cap=-1 rec=0 trig=1 erec=0 jobs=1 q=0 send=1 fgOwn=0] |
| Prefire | PASS | Prefire key F4 tapped: Fire/Place (LMB) 2 down, Wall (Q) 1 down. |
| Wall Retake | PASS | Retake key F5 tapped: Fire/Place (LMB) 2 down, Wall (Q) 1 down. |
| Click sprint | PASS | Left click sent: Sprint (LShift) 1 down. [dbg run=1 on=1 fire=0x201 cap=-1 rec=0] |
| Zenn Mantle | PASS | Mantle key F6 held 280 ms: Jump (Space) 8 down. |
| Crouch Peek | PASS | Left click sent: Crouch (LCtrl) 2 down. [dbg run=1 on=1 fire=0x201 cap=-1 rec=0] |
| Anti Aim | PASS | Crouch key LCtrl held 200 ms: Crouch (LCtrl) 5 down. |
| Weapon Pullout | PASS | Quick reset finished with Weapon Pullout on: Pickaxe slot (1) 1 down. |
| Quick Fire | PASS | Quick Fire key F7 held 200 ms: Pickaxe (1) 1 down, Shotgun (2) 1 down, Fire (LMB) 1 down/1 up. |
| Fast Heal | PASS | Heal key F9 tapped: Heal slot (4) 1 down, Fire (LMB) 1 down. |
| Pickup | PASS | Pickup key F10 held 190 ms: Interact (G) 4 down, 4 after release (stops). |
| Own Combo | PASS | Combo key T tapped (4 recorded keys: E down/up, Q down/up): E key 1 down, Q key 1 down; after second tap 1 (stopped). Output trace: 12+ 12- 10+ 10-  |
| Dynamic sensitivity | PASS | Aim key LAlt held with relative mouse moves (+12,+5 then +6,+3 then +4,+2): aimActive=1, LAlt vk=0xA4, scaled mouse move outputs=3. Output trace: 2FF+ 2FF+ 2FF+  |

## Other checks: 4 of 4 passed

| Check | Result | Detail |
|---|---|---|
| Keybind change | PASS | Quick reset key captured from real key input: F3 -> K (binds=K, profile JSON has new key=yes); captured F3 again -> F3 (saved=yes, Macros.json written=yes). |
| Profile save and load | PASS | Saved profile "DeskTest" (Drag edit on, delay 33 ms, Single key K, 2 combo events): file=yes listed=yes; cleared state, loaded it back=yes (restored=yes); deleted=yes. |
| Share code | PASS | Share code made (5103 chars, starts with infinity-profile:); after clearing state it restored Drag edit on / delay 44 ms / Single key K / 2 combo events=yes; a bad code was rejected=yes. |
| HUD on and off | PASS | HUD shown with menu closed, then all 5 HUD parts turned off: full-screen captures differ by 138070 pixels; Macros.json saved the off state=yes; HUD turned back on and menu reopened. |

## Screenshots: 32 full-screen PNGs in `docs/screenshots/`

- `01_editing_fullscreen.png — Editing — Drag edit, Single edit, Double edit, Simple edit, Quick reset, Edit assist`
- `02_editing_bottom_fullscreen.png — Editing — Drag edit, Single edit, Double edit, Simple edit, Quick reset, Edit assist (rest of the page, scrolled down)`
- `03_building_fullscreen.png — Building — Instant build, Prefire, Retake`
- `04_building_bottom_fullscreen.png — Building — Instant build, Prefire, Retake (rest of the page, scrolled down)`
- `05_movement_fullscreen.png — Movement — Click sprint, Mantle, Crouch peek, Anti-aim`
- `06_movement_bottom_fullscreen.png — Movement — Click sprint, Mantle, Crouch peek, Anti-aim (rest of the page, scrolled down)`
- `07_utility_fullscreen.png — Utility — Weapon Pullout, Quick Fire, Fast Heal, Pickup, Own Combo`
- `08_utility_bottom_fullscreen.png — Utility — Weapon Pullout, Quick Fire, Fast Heal, Pickup, Own Combo (rest of the page, scrolled down)`
- `09_aim_fullscreen.png — Aim — Dynamic sensitivity`
- `10_aim_bottom_fullscreen.png — Aim — Dynamic sensitivity (rest of the page, scrolled down)`
- `11_keys_fullscreen.png — Keys — your keybindings`
- `12_keys_bottom_fullscreen.png — Keys — your keybindings (rest of the page, scrolled down)`
- `13_profiles_fullscreen.png — Profiles — save, load and share profiles`
- `14_colours_fullscreen.png — Colours — accent colour and background effect`
- `15_colours_effect_picker_fullscreen.png — Colours — Background effect picker open (all 14 effects)`
- `16_colours_bottom_fullscreen.png — Colours — Glass and Interface sections (scrolled down)`
- `17_visuals_fullscreen.png — Visuals — HUD parts, look and live preview`
- `18_visuals_bottom_fullscreen.png — Visuals — HUD parts, look and live preview (rest of the page, scrolled down)`
- `19_settings_fullscreen.png — Settings — window, game and app behaviour`
- `20_settings_bottom_fullscreen.png — Settings — window, game and app behaviour (rest of the page, scrolled down)`
- `21_search_fullscreen.png — Search — results for "edit"`
- `22_tutorial_welcome_fullscreen.png — Tutorial page 1 of 6 — Welcome`
- `23_tutorial_start_stop_fullscreen.png — Tutorial page 2 of 6 — Start and stop`
- `24_tutorial_game_keys_fullscreen.png — Tutorial page 3 of 6 — Game keys`
- `25_tutorial_macros_fullscreen.png — Tutorial page 4 of 6 — Macros`
- `26_tutorial_open_menu_fullscreen.png — Tutorial page 5 of 6 — Open menu key`
- `27_tutorial_ready_fullscreen.png — Tutorial page 6 of 6 — Ready`
- `28_infinity_popup_fullscreen.png — Infinity logo menu popup`
- `29_hud_on_fullscreen.png — HUD on — watermark, macro list, key view, mouse and ribbon over the desktop (menu closed)`
- `30_hud_off_fullscreen.png — HUD off — every HUD part disabled over the desktop (menu closed)`
- `31_edit_assist_settings_fullscreen.png — Edit assist — settings card (During drag edit: Less hand movement 35 %, Slow down on tiles 40 %, Reach 600 px, Trust last build 1500 ms, Screen delay 12 ms)`
- `32_edit_assist_settings_bottom_fullscreen.png — Edit assist — settings card, scrolled down (Tile colour RGB 20/153/242, Options: Show what it sees and Skip my character)`

## Full log

```
Infinity desktop test start
Screen 1024x768, window client 930x634, session 2
Window visible=1 rect=(40,60)-(984,708)
WINDOW SEEN at macros start: class=#32770 title=System Properties pid=4288 exe=C:\Windows\System32\SystemPropertiesPerformance.exe rect=311,319,731,511
WINDOW SEEN at macros start: class=CASCADIA_HOSTING_WINDOW_CLASS title=C:\ProgramData\GitHub\HostedComputeAgent\hosted-compute-agent pid=10164 exe=C:\Program Files\WindowsApps\Microsoft.WindowsTerminal_1.23.20211.0_x64__8wekyb3d8bbwe\WindowsTerminal.exe rect=-32000,-32000,-31840,-31972
MACRO PASS  Drag edit :: Edit key C sent: Select (O) output saw 1 down, 1 up.
MACRO PASS  Single edit :: Edit key C tapped: Edit (C) 2 down/2 up, Select (O) 1 down/1 up.
MACRO PASS  Double edit :: Edit key C held 350 ms: Edit (C) 11 down, Select (O) 5 down. Output trace: 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 2E- 18+ 18- 2E+ 2E- 2E+ 
MACRO PASS  Simple edit :: Edit key C held 130 ms: Edit (C) 4 down.
MACRO PASS  Quick reset :: Quick reset key F3 tapped: Edit (C) 2 down, Reset (RMB) 1 down/1 up.
MACRO PASS  Edit assist :: Drag edit key C held over a blue 96x96 test tile at (300,300): tile finder saw 3 tile(s); 3 real moves of -8,0 px toward the tile gave 3 scaled mouse moves, last -9,0 -> -12,0 px (scale 135 %, boost 35 %); 2 moves away and 1 after release gave 0 and 0 scaled moves. Output trace: 18+ 2FE+ 2FE+ 2FE+ 18-  [dbg run=1 dragOn=1 edit=0x2E cap=-1 rec=0 send=1 fgOwn=0 trig=1 erec=0 edrag=1 jobs=0 q=0]
MACRO PASS  Instant build :: Wall key Q held until Place went down: Place (LMB) 1 down/1 up. [dbg run=1 on=1 wall=0x10 place=0x201 pieceWall=1 cap=-1 rec=0 trig=1 erec=0 jobs=1 q=0 send=1 fgOwn=0]
WINDOW SEEN at before prefire: class=Microsoft.UI.Content.PopupWindowSiteBridge title=PopupHost pid=1912 exe=C:\Windows\explorer.exe rect=0,0,0,0
MACRO PASS  Prefire :: Prefire key F4 tapped: Fire/Place (LMB) 2 down, Wall (Q) 1 down.
MACRO PASS  Wall Retake :: Retake key F5 tapped: Fire/Place (LMB) 2 down, Wall (Q) 1 down.
MACRO PASS  Click sprint :: Left click sent: Sprint (LShift) 1 down. [dbg run=1 on=1 fire=0x201 cap=-1 rec=0]
MACRO PASS  Zenn Mantle :: Mantle key F6 held 280 ms: Jump (Space) 8 down.
MACRO PASS  Crouch Peek :: Left click sent: Crouch (LCtrl) 2 down. [dbg run=1 on=1 fire=0x201 cap=-1 rec=0]
MACRO PASS  Anti Aim :: Crouch key LCtrl held 200 ms: Crouch (LCtrl) 5 down.
MACRO PASS  Weapon Pullout :: Quick reset finished with Weapon Pullout on: Pickaxe slot (1) 1 down.
MACRO PASS  Quick Fire :: Quick Fire key F7 held 200 ms: Pickaxe (1) 1 down, Shotgun (2) 1 down, Fire (LMB) 1 down/1 up.
MACRO PASS  Fast Heal :: Heal key F9 tapped: Heal slot (4) 1 down, Fire (LMB) 1 down.
MACRO PASS  Pickup :: Pickup key F10 held 190 ms: Interact (G) 4 down, 4 after release (stops).
MACRO PASS  Own Combo :: Combo key T tapped (4 recorded keys: E down/up, Q down/up): E key 1 down, Q key 1 down; after second tap 1 (stopped). Output trace: 12+ 12- 10+ 10- 
MACRO PASS  Dynamic sensitivity :: Aim key LAlt held with relative mouse moves (+12,+5 then +6,+3 then +4,+2): aimActive=1, LAlt vk=0xA4, scaled mouse move outputs=3. Output trace: 2FF+ 2FF+ 2FF+ 
CHECK PASS  Keybind change :: Quick reset key captured from real key input: F3 -> K (binds=K, profile JSON has new key=yes); captured F3 again -> F3 (saved=yes, Macros.json written=yes).
CHECK PASS  Profile save and load :: Saved profile "DeskTest" (Drag edit on, delay 33 ms, Single key K, 2 combo events): file=yes listed=yes; cleared state, loaded it back=yes (restored=yes); deleted=yes.
CHECK PASS  Share code :: Share code made (5103 chars, starts with infinity-profile:); after clearing state it restored Drag edit on / delay 44 ms / Single key K / 2 combo events=yes; a bad code was rejected=yes.
SHOT PASS 01_editing_fullscreen.png (1024x768)
SHOT PASS 02_editing_bottom_fullscreen.png (1024x768)
SHOT PASS 03_building_fullscreen.png (1024x768)
SHOT PASS 04_building_bottom_fullscreen.png (1024x768)
SHOT PASS 05_movement_fullscreen.png (1024x768)
SHOT PASS 06_movement_bottom_fullscreen.png (1024x768)
SHOT PASS 07_utility_fullscreen.png (1024x768)
SHOT PASS 08_utility_bottom_fullscreen.png (1024x768)
SHOT PASS 09_aim_fullscreen.png (1024x768)
SHOT PASS 10_aim_bottom_fullscreen.png (1024x768)
SHOT PASS 11_keys_fullscreen.png (1024x768)
SHOT PASS 12_keys_bottom_fullscreen.png (1024x768)
SHOT PASS 13_profiles_fullscreen.png (1024x768)
SHOT PASS 14_colours_fullscreen.png (1024x768)
SHOT PASS 15_colours_effect_picker_fullscreen.png (1024x768)
SHOT PASS 16_colours_bottom_fullscreen.png (1024x768)
SHOT PASS 17_visuals_fullscreen.png (1024x768)
SHOT PASS 18_visuals_bottom_fullscreen.png (1024x768)
SHOT PASS 19_settings_fullscreen.png (1024x768)
SHOT PASS 20_settings_bottom_fullscreen.png (1024x768)
SHOT PASS 21_search_fullscreen.png (1024x768)
SHOT PASS 22_tutorial_welcome_fullscreen.png (1024x768)
SHOT PASS 23_tutorial_start_stop_fullscreen.png (1024x768)
SHOT PASS 24_tutorial_game_keys_fullscreen.png (1024x768)
SHOT PASS 25_tutorial_macros_fullscreen.png (1024x768)
SHOT PASS 26_tutorial_open_menu_fullscreen.png (1024x768)
SHOT PASS 27_tutorial_ready_fullscreen.png (1024x768)
SHOT PASS 28_infinity_popup_fullscreen.png (1024x768)
OUTSIDE CLICK for stray overlay [class=#32770 title=System Properties pid=4288 exe=C:\Windows\System32\SystemPropertiesPerformance.exe err=0 rect=311,319,731,511 vis=1] (still there, hide fallback)
SHOT PASS 29_hud_on_fullscreen.png (1024x768)
SHOT PASS 30_hud_off_fullscreen.png (1024x768)
CHECK PASS  HUD on and off :: HUD shown with menu closed, then all 5 HUD parts turned off: full-screen captures differ by 138070 pixels; Macros.json saved the off state=yes; HUD turned back on and menu reopened.
SHOT PASS 31_edit_assist_settings_fullscreen.png (1024x768)
SHOT PASS 32_edit_assist_settings_bottom_fullscreen.png (1024x768)
```
