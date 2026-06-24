import sys
import os
import json
import glob
from PIL import Image, ImageDraw

# Try different scale values
scales = [5.22, 5.24, 5.26, 5.28, 5.30]
# Also pos_y
pos_y_opts = [3328, 3310, 3300]

def generate_heatmap(scale, pos_y, pos_x=-2796):
    img_path = "map/de_anubis_radar_psd.png"
    base_img = Image.open(img_path).convert("RGBA")
    w, h = base_img.size
    heatmap = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    pixels = [[ [0,0] for _ in range(h)] for _ in range(w)]
    
    json_files = glob.glob("extracted_match_data/spirit-vs-falcons-m1-anubis/round_*.json")
    for json_file in json_files[:5]: # just first 5 rounds to be fast
        with open(json_file, "r") as f:
            round_data = json.load(f)
        for frame in round_data.get("frames", []):
            for side in ["t", "ct"]:
                for p in frame.get(side, {}).get("players", []):
                    x, y = p["x"], p["y"]
                    u = int((x - pos_x) / scale)
                    v = int((pos_y - y) / scale)
                    if 0 <= u < w and 0 <= v < h:
                        pixels[u][v][0 if side == "t" else 1] += 1
                            
    draw = ImageDraw.Draw(heatmap)
    for i in range(w):
        for j in range(h):
            tc, cc = pixels[i][j][0], pixels[i][j][1]
            if tc > 0 or cc > 0:
                draw.point((i, j), fill=(255, 0, 0, 255) if tc > cc else (0, 120, 255, 255))
                        
    out_img = Image.alpha_composite(base_img, heatmap)
    out_img.save(f"screenshot/anubis_s{scale}_y{pos_y}.png")
    print(f"Saved screenshot/anubis_s{scale}_y{pos_y}.png")

for s in scales:
    generate_heatmap(s, 3328)
