import os
import sys
from demoparser2 import DemoParser
from duel_analyzer import DuelAnalyzer

input_path = "demos"
base_out_dir = "extracted_match_data"

dem_files = [os.path.join(input_path, f) for f in os.listdir(input_path) if f.endswith(".dem")]
print(f"[*] Found {len(dem_files)} demos to parse for CSVs.")

for dem_file in dem_files:
    base = os.path.splitext(os.path.basename(dem_file))[0]
    out_dir = os.path.join(base_out_dir, base)
    os.makedirs(out_dir, exist_ok=True)
    
    timeline_csv = os.path.join(out_dir, "match_events.csv")
    stats_csv = os.path.join(out_dir, "mechanical_baselines.csv")
    
    if os.path.exists(timeline_csv):
        print(f"[*] Skipping {dem_file}, CSVs already exist.")
        continue
        
    print(f"[*] Parsing {dem_file} for DuelAnalyzer...")
    try:
        parser = DemoParser(dem_file)
        
        import pandas as pd
        def _parse(evt, **kwargs):
            res = parser.parse_event(evt, **kwargs)
            return pd.DataFrame() if isinstance(res, list) else res

        df_hurt = _parse("player_hurt")
        df_weapon_fire = _parse("weapon_fire")
        df_death = _parse("player_death", other=["attacker_name", "weapon"])
        df_bomb = _parse("bomb_planted", other=["site"])
        
        analyzer = DuelAnalyzer(os.path.basename(dem_file))
        
        # Parse all ticks for X, Y, and m_bSpotted to find all peeks (including info peeks)
        df_all_ticks = parser.parse_ticks(["m_bSpotted", "X", "Y", "team_name", "team_clan_name"])
        
        if not df_all_ticks.empty and "name" in df_all_ticks.columns:
            # We don't need to rename flash_duration anymore as we just rely on spotted and velocity
            analyzer.process_match(df_hurt, df_all_ticks, df_weapon_fire, df_death, df_bomb)
            analyzer.export_to_csv(timeline_csv, stats_csv)
    except Exception as e:
        print(f"[!] Failed for {dem_file}: {e}")

print("[*] Fast CSV generation complete.")
