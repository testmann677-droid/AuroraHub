#!/usr/bin/env python3
"""Side-by-side and difference images between the original Infinity.exe and the rebuild.

Usage: python tools/compare.py <original_dir> <rebuild_dir> <out_dir>

The original screenshots are 1024x768 full-screen captures of the original app running on
the Windows desktop. The rebuild screenshots are the full-screen captures of the desktop
test (docs/screenshots/*_fullscreen.png) and the offscreen screenshots of the rebuild.
Both are cropped to the original window area (the 816x557 glass card at 104,105) unless
the view is full-screen (grid overview, HUD).
"""
import glob
import json
import os
import sys

from PIL import Image, ImageChops, ImageDraw
import numpy as np

CARD = (104, 105, 920, 662)      # x0, y0, x1, y1 of the original menu card on 1024x768
THRESHOLD = 24                    # a pixel counts as different when any channel differs by more than this

ROWS = [
    # id, title, original reference, crop, rebuild candidates (exact names, first existing wins)
    ("01_editing", "Editing", "orig_01_editing.png", "card", ["01_editing_fullscreen.png", "01_editing.png"]),
    ("02_building", "Building", "orig_02_building.png", "card", ["02_building_fullscreen.png", "02_building.png"]),
    ("03_movement", "Movement", "orig_03_movement.png", "card", ["03_movement_fullscreen.png", "03_movement.png"]),
    ("04_utility", "Utility", "orig_04_utility.png", "card", ["04_utility_fullscreen.png", "04_utility.png"]),
    ("05_aim", "Aim", "orig_05_aim.png", "card", ["05_aim_fullscreen.png", "05_aim.png"]),
    ("06_keys", "Keys", "orig_06_keys.png", "card", ["06_keys_fullscreen.png", "06_keys.png"]),
    ("07_colours", "Colours", "orig_colours.png", "card", ["08_colours_fullscreen.png", "07_colours.png"]),
    ("08_profiles", "Profiles", "orig_profiles.png", "card", ["07_profiles_fullscreen.png", "08_profiles.png"]),
    ("09_visuals", "Visuals over the game", "orig_visuals.png", "card", ["11_visuals_fullscreen.png", "09_visuals.png"]),
    ("10_settings", "Settings", "orig_settings.png", "card", ["12_settings_fullscreen.png", "13_settings_fullscreen.png", "10_settings.png"]),
    ("11_grid", "Grid overview", "orig_grid.png", "full", ["16_grid.png"]),
    ("12_detail", "Detail view (Drag edit)", "orig_detail.png", "card", ["15_detail_drag.png"]),
    ("hud", "HUD", "orig_hud.png", "full", ["19_hud_on_fullscreen.png", "23_hud_on_fullscreen.png"]),
    ("popup", "Popup (Infinity menu)", "orig_popup.png", "card", ["18_infinity_popup_fullscreen.png", "22_infinity_popup_fullscreen.png", "17_popup.png"]),
    ("tutorial", "Tutorial", "orig_tutorial.png", "card", ["14_tutorial_welcome_fullscreen.png", "16_tutorial_welcome_fullscreen.png", "12_tutorial_welcome.png"]),
]


def find_one(directory, patterns):
    for pat in patterns:
        hits = sorted(glob.glob(os.path.join(directory, pat)))
        if hits:
            return hits[0]
    return None


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return 2
    orig_dir, new_dir, out_dir = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out_dir, exist_ok=True)
    results = []
    md = ["# Original vs rebuild comparison\n",
          "Reference images: original Infinity.exe (SHA256 70e7cce857b5...ea1c) running on the Windows runner, 1024x768 full screen.\n",
          "Rebuild images: AuroraHub rebuild (this repository) on the same 1024x768 desktop.\n",
          "Both images are cropped to the original window area (the 816x557 menu card at 104,105..920,662); "
          "the grid overview and the HUD are full-screen views and are compared at 1024x768.\n",
          "Mismatch = share of pixels where any RGB channel differs by more than %d/255. Mean diff = average absolute channel difference (0..255).\n" % THRESHOLD,
          "| Page | Mismatch % | Mean diff | Side by side | Difference |",
          "|---|---:|---:|---|---|"]
    for rid, title, orig_name, crop, cands in ROWS:
        orig_path = os.path.join(orig_dir, orig_name)
        new_path = find_one(new_dir, cands)
        row = {"id": rid, "title": title, "original": orig_path, "rebuild": new_path}
        if not os.path.exists(orig_path) or not new_path:
            row["error"] = "missing image (original=%s, rebuild=%s)" % (os.path.exists(orig_path), bool(new_path))
            results.append(row)
            md.append("| %s | n/a | n/a | missing | missing |" % title)
            print("MISSING", rid, row["error"])
            continue
        o = Image.open(orig_path).convert("RGB")
        n = Image.open(new_path).convert("RGB")
        box = CARD if crop == "card" else (0, 0, 1024, 768)
        o = o.crop(box)
        n = n.crop(box)
        if n.size != o.size:
            canvas = Image.new("RGB", o.size, (0, 0, 0))
            canvas.paste(n, (0, 0))
            n = canvas
        a = np.asarray(o).astype(np.int16)
        b = np.asarray(n).astype(np.int16)
        d = np.abs(a - b)
        mismatch = float((d.max(axis=2) > THRESHOLD).mean() * 100.0)
        mean = float(d.mean())
        row.update({"mismatch_pct": round(mismatch, 2), "mean_abs_diff": round(mean, 2), "width": o.width, "height": o.height})
        results.append(row)

        # side by side (with a thin divider and a label bar)
        gap = 10
        bar = 26
        sbs = Image.new("RGB", (o.width * 2 + gap, o.height + bar), (14, 15, 17))
        sbs.paste(o, (0, bar))
        sbs.paste(n, (o.width + gap, bar))
        dr = ImageDraw.Draw(sbs)
        dr.text((6, 6), "Original Infinity.exe — %s" % title, fill=(236, 237, 239))
        dr.text((o.width + gap + 6, 6), "Rebuild — %s (mismatch %.2f%%)" % (title, mismatch), fill=(242, 169, 126))
        sbs.save(os.path.join(out_dir, rid + "_side_by_side.png"))

        # difference image (amplified x3)
        diff = ImageChops.difference(o, n)
        dn = np.asarray(diff).astype(np.int16)
        amp = np.clip(dn * 3, 0, 255).astype(np.uint8)
        Image.fromarray(amp, "RGB").save(os.path.join(out_dir, rid + "_diff.png"))

        md.append("| %s | %.2f%% | %.2f | `%s_side_by_side.png` | `%s_diff.png` |" % (title, mismatch, mean, rid, rid))
        print("%-14s %-24s mismatch %6.2f%%  mean diff %6.2f  (orig %s, rebuild %s)" % (rid, title, mismatch, mean, os.path.basename(orig_path), os.path.basename(new_path)))

    md.append("")
    md.append("Side-by-side images show the original on the left and the rebuild on the right. "
              "Difference images show |original - rebuild| per channel, amplified 3x.\n")
    with open(os.path.join(out_dir, "report.md"), "w", encoding="utf-8") as f:
        f.write("\n".join(md) + "\n")
    with open(os.path.join(out_dir, "results.json"), "w", encoding="utf-8") as f:
        json.dump(results, f, indent=2)
    rows_ok = [r for r in results if "mismatch_pct" in r]
    if len(rows_ok) != len(ROWS):
        print("some rows are missing images (%d of %d compared)" % (len(rows_ok), len(ROWS)))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
