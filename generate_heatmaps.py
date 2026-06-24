import sys
import os
import json
import glob
from PIL import Image, ImageDraw

MAP_DATA = {
    "de_mirage": {"pos_x": -3230, "pos_y": 1713, "scale": 5.0, "folder": "spirit-vs-falcons-m2-mirage", "image": "de_mirage_radar_psd.png"},
    "de_dust2": {"pos_x": -2476, "pos_y": 3239, "scale": 4.4, "folder": "spirit-vs-falcons-m3-dust2", "image": "de_dust2_radar_psd.png"},
    "de_ancient": {"pos_x": -2953, "pos_y": 2164, "scale": 5.0, "folder": "the-mongolz-vs-lynn-vision-ancient", "image": "de_ancient_radar_psd.png"},
    "de_anubis": {"pos_x": -2796, "pos_y": 3328, "scale": 5.22, "folder": "spirit-vs-falcons-m1-anubis", "image": "de_anubis_radar_psd.png"}
}

def generate_heatmap(map_name):
    data = MAP_DATA[map_name]
    pos_x, pos_y, scale = data["pos_x"], data["pos_y"], data["scale"]
    
    img_path = f"map/{data['image']}"
    if not os.path.exists(img_path):
        return
        
    base_img = Image.open(img_path).convert("RGBA")
    w, h = base_img.size
    
    heatmap = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    # We will accumulate intensity
    pixels = [[ [0,0] for _ in range(h)] for _ in range(w)] # [t_count, ct_count]
    
    json_files = glob.glob(f"extracted_match_data/{data['folder']}/round_*.json")
    for json_file in json_files:
        with open(json_file, "r") as f:
            round_data = json.load(f)
            
        for frame in round_data.get("frames", []):
            for side in ["t", "ct"]:
                for p in frame.get(side, {}).get("players", []):
                    x, y = p["x"], p["y"]
                    u = int((x - pos_x) / scale)
                    v = int((pos_y - y) / scale)
                    
                    if 0 <= u < w and 0 <= v < h:
                        if side == "t":
                            pixels[u][v][0] += 1
                        else:
                            pixels[u][v][1] += 1
                            
    # Render
    draw = ImageDraw.Draw(heatmap)
    for i in range(w):
        for j in range(h):
            tc = pixels[i][j][0]
            cc = pixels[i][j][1]
            if tc > 0 or cc > 0:
                # normalize roughly
                ta = min(255, tc * 5)
                ca = min(255, cc * 5)
                if ta > ca:
                    draw.point((i, j), fill=(255, 0, 0, ta))
                else:
                    draw.point((i, j), fill=(0, 120, 255, ca))
                        
    out_img = Image.alpha_composite(base_img, heatmap)
    out_file = f"screenshot/{map_name}_heatmap.png"
    out_img.save(out_file)
    print(f"Saved {out_file}")

for map_name in MAP_DATA.keys():
    generate_heatmap(map_name)
