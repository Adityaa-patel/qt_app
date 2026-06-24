#!/usr/bin/env python3
"""
Diagnostic tool: Generates per-map images showing ALL player positions
as raw dots overlaid on the radar image.

Uses alpha-channel checking (pixel alpha value) to determine if a position
lands on the transparent part of the radar PNG — no visual recognition needed.

Outputs:
  - diagnostic_output/<map_name>_positions.png  (dots on radar)
  - diagnostic_output/<map_name>_transparent.png (dots on transparent bg only)
  - Console report of in-bounds vs out-of-bounds percentages
"""

import json
import os
import sys
from PIL import Image, ImageDraw

# ── Map constants (current values from MapGraphicsView.cpp) ──────────────────
MAP_CONSTANTS = {
    "de_mirage":   {"pos_x": -3230, "pos_y": 1713,  "scale": 5.0},
    "de_inferno":  {"pos_x": -2087, "pos_y": 3870,  "scale": 4.9},
    "de_dust2":    {"pos_x": -2476, "pos_y": 3239,  "scale": 4.4},
    "de_nuke":     {"pos_x": -3453, "pos_y": 2887,  "scale": 7.0},
    "de_overpass": {"pos_x": -4831, "pos_y": 1781,  "scale": 5.2},
    "de_ancient":  {"pos_x": -2950, "pos_y": 2120,  "scale": 5.08},
    "de_anubis":   {"pos_x": -2750, "pos_y": 3300,  "scale": 5.27},
    "de_vertigo":  {"pos_x": -3168, "pos_y": 1762,  "scale": 4.0},
}

RADAR_DIR = "/home/useryay/Projects/scrap/src_code/src/qt_app/map/"
DATA_DIR  = "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data/"
OUT_DIR   = "/home/useryay/Projects/scrap/src_code/src/qt_app/diagnostic_output/"


def world_to_radar(world_x, world_y, pos_x, pos_y, scale):
    """Convert world coordinates to radar pixel coordinates."""
    u = (world_x - pos_x) / scale
    v = (pos_y - world_y) / scale
    return u, v


def load_all_positions(match_dir):
    """Load every alive-player position from every frame of every round."""
    positions = []  # list of (x, y, side)
    map_name = None

    for rnd_file in sorted(os.listdir(match_dir)):
        if not rnd_file.startswith("round_") or not rnd_file.endswith(".json"):
            continue
        path = os.path.join(match_dir, rnd_file)
        with open(path) as f:
            data = json.load(f)

        if map_name is None:
            map_name = data.get("mapName", "unknown")

        for frame in data.get("frames", []):
            for side_key, side_name in [("t", "T"), ("ct", "CT")]:
                team = frame.get(side_key, {})
                for p in team.get("players", []):
                    if p.get("isAlive", False):
                        positions.append((p["x"], p["y"], side_name))

    return map_name, positions


def check_alpha(radar_img, px, py):
    """Check if pixel (px, py) is on a non-transparent part of the radar image.
    Returns True if the pixel is on the visible (non-transparent) map area."""
    if px < 0 or py < 0 or px >= radar_img.width or py >= radar_img.height:
        return False
    # RGBA mode: check alpha channel
    pixel = radar_img.getpixel((px, py))
    if len(pixel) == 4:
        return pixel[3] > 10  # alpha > 10 means visible (not transparent)
    return True  # RGB mode, no alpha, assume visible


def generate_diagnostic(match_name, map_name, positions):
    """Generate diagnostic images for a single map/match."""
    consts = MAP_CONSTANTS.get(map_name)
    if consts is None:
        print(f"  ⚠ No constants for map '{map_name}', skipping")
        return

    radar_path = os.path.join(RADAR_DIR, f"{map_name}_radar_psd.png")
    if not os.path.exists(radar_path):
        print(f"  ⚠ Radar image not found: {radar_path}")
        return

    radar_img = Image.open(radar_path).convert("RGBA")
    W, H = radar_img.size  # Should be 1024x1024

    pos_x = consts["pos_x"]
    pos_y = consts["pos_y"]
    scale = consts["scale"]

    # Convert all positions to radar space
    radar_positions = []
    for wx, wy, side in positions:
        u, v = world_to_radar(wx, wy, pos_x, pos_y, scale)
        px, py = int(u), int(v)
        radar_positions.append((px, py, side))

    # Count statistics
    in_bounds = 0
    out_of_image = 0
    on_transparent = 0
    on_visible = 0

    for px, py, side in radar_positions:
        if px < 0 or py < 0 or px >= W or py >= H:
            out_of_image += 1
        elif check_alpha(radar_img, px, py):
            on_visible += 1
            in_bounds += 1
        else:
            on_transparent += 1

    total = len(radar_positions)

    print(f"\n  📊 {match_name} ({map_name})")
    print(f"     Total positions:    {total:,}")
    print(f"     On visible map:     {on_visible:,} ({100*on_visible/total:.1f}%)")
    print(f"     On transparent:     {on_transparent:,} ({100*on_transparent/total:.1f}%)")
    print(f"     Out of image:       {out_of_image:,} ({100*out_of_image/total:.1f}%)")

    # ── Image 1: Dots overlaid on radar ──────────────────────────────────────
    overlay = radar_img.copy()
    draw = ImageDraw.Draw(overlay)

    # Draw T positions (orange) and CT positions (blue)
    # Use small dots (2px radius) to avoid overwhelming the image
    for px, py, side in radar_positions:
        if 0 <= px < W and 0 <= py < H:
            if side == "T":
                color = (229, 107, 63, 180)   # Orange, semi-transparent
            else:
                color = (74, 144, 226, 180)    # Blue, semi-transparent
            draw.ellipse([px-1, py-1, px+1, py+1], fill=color)

    overlay_path = os.path.join(OUT_DIR, f"{match_name}_overlay.png")
    overlay.save(overlay_path)
    print(f"     → Saved: {overlay_path}")

    # ── Image 2: Dots on transparent background (shows pure positions) ───────
    transparent = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    draw2 = ImageDraw.Draw(transparent)

    for px, py, side in radar_positions:
        if 0 <= px < W and 0 <= py < H:
            if side == "T":
                color = (255, 80, 40, 200)
            else:
                color = (40, 120, 255, 200)
            draw2.ellipse([px-1, py-1, px+1, py+1], fill=color)

    trans_path = os.path.join(OUT_DIR, f"{match_name}_positions.png")
    transparent.save(trans_path)
    print(f"     → Saved: {trans_path}")

    # ── Image 3: Only positions that landed on TRANSPARENT (problem dots) ────
    if on_transparent > 0 or out_of_image > 0:
        problem = radar_img.copy()
        draw3 = ImageDraw.Draw(problem)

        for px, py, side in radar_positions:
            if px < 0 or py < 0 or px >= W or py >= H:
                # Clamp to edge for visualization
                cx = max(0, min(W-1, px))
                cy = max(0, min(H-1, py))
                draw3.ellipse([cx-3, cy-3, cx+3, cy+3], fill=(255, 0, 0, 255))
            elif not check_alpha(radar_img, px, py):
                draw3.ellipse([px-2, py-2, px+2, py+2], fill=(255, 255, 0, 255))

        problem_path = os.path.join(OUT_DIR, f"{match_name}_problems.png")
        problem.save(problem_path)
        print(f"     → Saved: {problem_path}")

    return {
        "total": total,
        "on_visible": on_visible,
        "on_transparent": on_transparent,
        "out_of_image": out_of_image,
    }


def auto_calibrate(map_name, positions, radar_img):
    """Try to find better pos_x, pos_y, scale by brute-force grid search.
    Maximizes the percentage of positions landing on non-transparent pixels."""
    W, H = radar_img.size

    # Get current constants as starting point
    consts = MAP_CONSTANTS.get(map_name, {"pos_x": -3000, "pos_y": 3000, "scale": 5.0})
    best_px, best_py, best_sc = consts["pos_x"], consts["pos_y"], consts["scale"]

    # Subsample positions for speed (use every 50th position)
    step = max(1, len(positions) // 2000)
    sampled = positions[::step]

    # Pre-build alpha mask for fast lookup
    alpha_mask = []
    for y in range(H):
        row = []
        for x in range(W):
            pixel = radar_img.getpixel((x, y))
            row.append(pixel[3] > 10 if len(pixel) == 4 else True)
        alpha_mask.append(row)

    def score(px_val, py_val, sc_val):
        good = 0
        for wx, wy, _ in sampled:
            u = int((wx - px_val) / sc_val)
            v = int((py_val - wy) / sc_val)
            if 0 <= u < W and 0 <= v < H and alpha_mask[v][u]:
                good += 1
        return good

    best_score = score(best_px, best_py, best_sc)
    print(f"     Current score: {best_score}/{len(sampled)} ({100*best_score/len(sampled):.1f}%)")

    # Coarse search around current values
    improved = False
    for dpx in range(-200, 201, 25):
        for dpy in range(-200, 201, 25):
            for dsc_i in range(-10, 11, 1):
                dsc = dsc_i * 0.05
                test_px = best_px + dpx
                test_py = best_py + dpy
                test_sc = best_sc + dsc
                if test_sc <= 0:
                    continue
                s = score(test_px, test_py, test_sc)
                if s > best_score:
                    best_score = s
                    best_px, best_py, best_sc = test_px, test_py, test_sc
                    improved = True

    if improved:
        # Fine-tune
        for dpx in range(-30, 31, 5):
            for dpy in range(-30, 31, 5):
                for dsc_i in range(-5, 6, 1):
                    dsc = dsc_i * 0.01
                    test_px = best_px + dpx
                    test_py = best_py + dpy
                    test_sc = best_sc + dsc
                    if test_sc <= 0:
                        continue
                    s = score(test_px, test_py, test_sc)
                    if s > best_score:
                        best_score = s
                        best_px, best_py, best_sc = test_px, test_py, test_sc

    print(f"     Best score:    {best_score}/{len(sampled)} ({100*best_score/len(sampled):.1f}%)")
    print(f"     Best constants: pos_x={best_px}, pos_y={best_py}, scale={best_sc:.2f}")

    return best_px, best_py, best_sc


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    print("=" * 60)
    print("CS2Demoo Diagnostic Position Plotter")
    print("=" * 60)

    do_calibrate = "--calibrate" in sys.argv

    results = {}

    for match_dir_name in sorted(os.listdir(DATA_DIR)):
        match_path = os.path.join(DATA_DIR, match_dir_name)
        if not os.path.isdir(match_path):
            continue

        print(f"\nProcessing: {match_dir_name}")
        map_name, positions = load_all_positions(match_path)

        if not positions:
            print(f"  ⚠ No positions found, skipping")
            continue

        print(f"  Map: {map_name}, Positions: {len(positions):,}")

        stats = generate_diagnostic(match_dir_name, map_name, positions)
        if stats:
            results[match_dir_name] = stats

        # Optional auto-calibration
        if do_calibrate and map_name in MAP_CONSTANTS:
            radar_path = os.path.join(RADAR_DIR, f"{map_name}_radar_psd.png")
            if os.path.exists(radar_path):
                radar_img = Image.open(radar_path).convert("RGBA")
                print(f"\n  🔧 Auto-calibrating {map_name}...")
                new_px, new_py, new_sc = auto_calibrate(map_name, positions, radar_img)

                # Re-generate with calibrated values
                MAP_CONSTANTS[map_name] = {"pos_x": new_px, "pos_y": new_py, "scale": new_sc}
                stats2 = generate_diagnostic(f"{match_dir_name}_calibrated", map_name, positions)
                if stats2:
                    results[f"{match_dir_name}_calibrated"] = stats2

    # Summary
    print("\n" + "=" * 60)
    print("SUMMARY")
    print("=" * 60)
    for name, stats in results.items():
        pct = 100 * stats["on_visible"] / stats["total"] if stats["total"] > 0 else 0
        print(f"  {name}: {pct:.1f}% on visible map")

    print(f"\nDiagnostic images saved to: {OUT_DIR}")


if __name__ == "__main__":
    main()
