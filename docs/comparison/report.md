# Original vs rebuild comparison

Reference images: original Infinity.exe (SHA256 70e7cce857b5...ea1c) running on the Windows runner, 1024x768 full screen.

Rebuild images: AuroraHub rebuild (this repository) on the same 1024x768 desktop.

Both images are cropped to the original window area (the 816x557 menu card at 104,105..920,662); the grid overview and the HUD are full-screen views and are compared at 1024x768.

Mismatch = share of pixels where any RGB channel differs by more than 24/255. Mean diff = average absolute channel difference (0..255).

| Page | Mismatch % | Mean diff | Side by side | Difference |
|---|---:|---:|---|---|
| Editing | 2.68% | 2.71 | `01_editing_side_by_side.png` | `01_editing_diff.png` |
| Building | 1.94% | 2.14 | `02_building_side_by_side.png` | `02_building_diff.png` |
| Movement | 2.22% | 2.61 | `03_movement_side_by_side.png` | `03_movement_diff.png` |
| Utility | 3.35% | 3.45 | `04_utility_side_by_side.png` | `04_utility_diff.png` |
| Aim | 4.26% | 4.34 | `05_aim_side_by_side.png` | `05_aim_diff.png` |
| Keys | 7.47% | 6.22 | `06_keys_side_by_side.png` | `06_keys_diff.png` |
| Colours | 3.52% | 4.50 | `07_colours_side_by_side.png` | `07_colours_diff.png` |
| Profiles | 2.22% | 2.59 | `08_profiles_side_by_side.png` | `08_profiles_diff.png` |
| Visuals over the game | 7.01% | 6.46 | `09_visuals_side_by_side.png` | `09_visuals_diff.png` |
| Settings | 3.28% | 6.09 | `10_settings_side_by_side.png` | `10_settings_diff.png` |
| Grid overview | 2.58% | 3.96 | `11_grid_side_by_side.png` | `11_grid_diff.png` |
| Detail view (Drag edit) | 4.43% | 3.82 | `12_detail_side_by_side.png` | `12_detail_diff.png` |
| HUD | 2.61% | 1.79 | `hud_side_by_side.png` | `hud_diff.png` |
| Popup (Infinity menu) | 7.03% | 6.46 | `popup_side_by_side.png` | `popup_diff.png` |
| Tutorial | 3.70% | 3.81 | `tutorial_side_by_side.png` | `tutorial_diff.png` |

Side-by-side images show the original on the left and the rebuild on the right. Difference images show |original - rebuild| per channel, amplified 3x.

