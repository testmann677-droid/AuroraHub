# Original vs rebuild comparison

Reference images: original Infinity.exe (SHA256 70e7cce857b5...ea1c) running on the Windows runner, 1024x768 full screen.

Rebuild images: AuroraHub rebuild (this repository) on the same 1024x768 desktop.

Both images are cropped to the original window area (the 816x557 menu card at 104,105..920,662); the grid overview and the HUD are full-screen views and are compared at 1024x768.

Mismatch = share of pixels where any RGB channel differs by more than 24/255. Mean diff = average absolute channel difference (0..255).

| Page | Mismatch % | Mean diff | Side by side | Difference |
|---|---:|---:|---|---|
| Editing | 10.91% | 10.66 | `01_editing_side_by_side.png` | `01_editing_diff.png` |
| Building | 6.67% | 7.14 | `02_building_side_by_side.png` | `02_building_diff.png` |
| Movement | 7.89% | 8.14 | `03_movement_side_by_side.png` | `03_movement_diff.png` |
| Utility | 9.28% | 9.25 | `04_utility_side_by_side.png` | `04_utility_diff.png` |
| Aim | 10.12% | 9.33 | `05_aim_side_by_side.png` | `05_aim_diff.png` |
| Keys | 28.70% | 22.77 | `06_keys_side_by_side.png` | `06_keys_diff.png` |
| Colours | 14.28% | 16.25 | `07_colours_side_by_side.png` | `07_colours_diff.png` |
| Profiles | 11.67% | 13.39 | `08_profiles_side_by_side.png` | `08_profiles_diff.png` |
| Visuals over the game | 27.43% | 25.55 | `09_visuals_side_by_side.png` | `09_visuals_diff.png` |
| Settings | 9.43% | 12.11 | `10_settings_side_by_side.png` | `10_settings_diff.png` |
| Grid overview | 10.10% | 9.16 | `11_grid_side_by_side.png` | `11_grid_diff.png` |
| Detail view (Drag edit) | 16.89% | 17.33 | `12_detail_side_by_side.png` | `12_detail_diff.png` |
| HUD | 7.05% | 3.43 | `hud_side_by_side.png` | `hud_diff.png` |
| Popup (Infinity menu) | 12.33% | 14.77 | `popup_side_by_side.png` | `popup_diff.png` |
| Tutorial | 9.36% | 17.60 | `tutorial_side_by_side.png` | `tutorial_diff.png` |

Side-by-side images show the original on the left and the rebuild on the right. Difference images show |original - rebuild| per channel, amplified 3x.

