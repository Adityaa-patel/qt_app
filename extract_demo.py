"""
Extract player positions and round data from a CS2 .dem file
into per-round JSON files compatible with the CS2 Demoo Qt app.

Usage: python3 extract_demo.py <demo_file.dem> [output_dir]
"""

import sys
import os
import json
import time
from demoparser2 import DemoParser

TICK_SAMPLE_RATE = 1  # Sample every tick (64 frames per second)

def extract_demo(dem_path, output_dir):
    print(f"[*] Parsing: {dem_path}")
    start = time.time()
    
    parser = DemoParser(dem_path)
    
    header = parser.parse_header()
    map_name = header.get("map_name", "de_airport")
    print(f"[*] Map: {map_name}")
    
    df_freeze = parser.parse_event("round_freeze_end")
    df_end = parser.parse_event("round_end", other=["winner", "reason"])
    
    freeze_ticks = df_freeze["tick"].tolist()
    
    if(len(freeze_ticks) != len(df_end)):
        print("start or endd round missed")
    num_rounds = len(freeze_ticks)
    print(f"[*] Found {num_rounds} rounds")
    
    player_info = parser.parse_player_info()
    team_map = {}
    for _, row in player_info.iterrows():
        team_map[row["steamid"]] = {
            "name": row["name"],
            "team_number": row["team_number"]
        }
    
    t_players = [v["name"] for v in team_map.values() if v["team_number"] == 2]
    ct_players = [v["name"] for v in team_map.values() if v["team_number"] == 3]
    
    t_players = [v["name"] for v in team_map.values() if v["team_number"] == 2]
    ct_players = [v["name"] for v in team_map.values() if v["team_number"] == 3]
    
    # We will dynamically determine the team names per round using CCSTeam.m_szClanTeamname
    t_team_name = "Terrorists"
    ct_team_name = "Counter-Terrorists"

    
    import pandas as pd
    def _parse(evt, **kwargs):
        res = parser.parse_event(evt, **kwargs)
        return pd.DataFrame() if isinstance(res, list) else res

    df_kills = _parse("player_death", player=["X", "Y", "Z"], other=["attacker_name", "weapon"])
    
    # ── Parse grenade events for smoke clouds, molotov fires, and trajectories ──
    print("[*] Parsing grenade events...")
    df_grenades = parser.parse_grenades().dropna(subset=["x", "y"])
    df_smoke_det = _parse("smokegrenade_detonate")
    df_smoke_exp = _parse("smokegrenade_expired")
    df_inferno_start = _parse("inferno_startburn")
    df_inferno_exp = _parse("inferno_expire")
    df_he_det = _parse("hegrenade_detonate")
    df_flash_det = _parse("flashbang_detonate")
    df_hurt = _parse("player_hurt")
    df_grenade_thrown = _parse("grenade_thrown", player=["X", "Y", "Z"])
    
    # Build lookup tables: entityid -> (start_tick, end_tick, x, y, z, thrower)
    smoke_events = []  # list of {entityid, start_tick, end_tick, x, y, z, thrower, throw_x, throw_y, throw_z}
    for _, row in df_smoke_det.iterrows():
        eid = int(row["entityid"])
        det_tick = int(row["tick"])
        sx, sy, sz = float(row["x"]), float(row["y"]), float(row["z"])
        thrower = str(row.get("user_name", ""))
        # Find matching expiry
        exp_rows = df_smoke_exp[df_smoke_exp["entityid"] == eid]
        exp_rows = exp_rows[exp_rows["tick"] >= det_tick]
        if not exp_rows.empty and (int(exp_rows.iloc[0]["tick"]) - det_tick) <= 1500:
            exp_tick = int(exp_rows.iloc[0]["tick"])
        else:
            exp_tick = det_tick + 1412
        # Find throw position from grenade_thrown (closest smoke throw before detonate by same thrower)
        throw_x, throw_y, throw_z = sx, sy, sz  # fallback to detonate pos
        thrown_smokes = df_grenade_thrown[
            (df_grenade_thrown["weapon"] == "smokegrenade") &
            (df_grenade_thrown["user_name"] == thrower) &
            (df_grenade_thrown["tick"] <= det_tick)
        ] if not df_grenade_thrown.empty else pd.DataFrame()
        if not thrown_smokes.empty:
            best = thrown_smokes.iloc[-1]  # most recent throw before detonate
            throw_x = float(best["user_X"])
            throw_y = float(best["user_Y"])
            throw_z = float(best["user_Z"])
        
        traj_df = df_grenades[(df_grenades["grenade_entity_id"] == eid) & (df_grenades["tick"] <= det_tick) & (df_grenades["tick"] >= det_tick - 1500)]
        trajectory = traj_df[["x", "y"]].values.tolist() if not traj_df.empty else []

        smoke_events.append({
            "entityid": eid, "start_tick": det_tick, "end_tick": exp_tick,
            "x": sx, "y": sy, "z": sz,
            "thrower": thrower,
            "throw_x": throw_x, "throw_y": throw_y, "throw_z": throw_z,
            "trajectory": trajectory
        })
    
    fire_events = []  # molotov / incendiary infernos
    for _, row in df_inferno_start.iterrows():
        eid = int(row["entityid"])
        start_tick = int(row["tick"])
        fx, fy, fz = float(row["x"]), float(row["y"]), float(row["z"])
        thrower = str(row.get("user_name", ""))
        exp_rows = df_inferno_exp[df_inferno_exp["entityid"] == eid]
        exp_rows = exp_rows[exp_rows["tick"] >= start_tick]
        if not exp_rows.empty and (int(exp_rows.iloc[0]["tick"]) - start_tick) <= 600:
            exp_tick = int(exp_rows.iloc[0]["tick"])
        else:
            exp_tick = start_tick + 448
        # Find throw position
        throw_x, throw_y, throw_z = fx, fy, fz
        thrown_mollies = df_grenade_thrown[
            (df_grenade_thrown["weapon"].isin(["molotov", "incgrenade"])) &
            (df_grenade_thrown["user_name"] == thrower) &
            (df_grenade_thrown["tick"] <= start_tick)
        ] if not df_grenade_thrown.empty else pd.DataFrame()
        if not thrown_mollies.empty:
            best = thrown_mollies.iloc[-1]
            throw_x = float(best["user_X"])
            throw_y = float(best["user_Y"])
            throw_z = float(best["user_Z"])
        
        traj_df = df_grenades[(df_grenades["grenade_entity_id"] == eid) & (df_grenades["tick"] <= start_tick) & (df_grenades["tick"] >= start_tick - 1500)]
        trajectory = traj_df[["x", "y"]].values.tolist() if not traj_df.empty else []

        fire_events.append({
            "entityid": eid, "start_tick": start_tick, "end_tick": exp_tick,
            "x": fx, "y": fy, "z": fz,
            "thrower": thrower,
            "throw_x": throw_x, "throw_y": throw_y, "throw_z": throw_z,
            "trajectory": trajectory
        })
        
    nade_events = []
    for _, row in df_he_det.iterrows():
        eid = int(row["entityid"])
        det_tick = int(row["tick"])
        hx, hy, hz = float(row["x"]), float(row["y"]), float(row["z"])
        thrower = str(row.get("user_name", ""))
        throw_x, throw_y, throw_z = hx, hy, hz
        thrown = df_grenade_thrown[
            (df_grenade_thrown["weapon"] == "hegrenade") &
            (df_grenade_thrown["user_name"] == thrower) &
            (df_grenade_thrown["tick"] <= det_tick)
        ] if not df_grenade_thrown.empty else pd.DataFrame()
        if not thrown.empty:
            best = thrown.iloc[-1]
            throw_x = float(best["user_X"])
            throw_y = float(best["user_Y"])
            throw_z = float(best["user_Z"])
        
        traj_df = df_grenades[(df_grenades["grenade_entity_id"] == eid) & (df_grenades["tick"] <= det_tick) & (df_grenades["tick"] >= det_tick - 1500)]
        trajectory = traj_df[["x", "y"]].values.tolist() if not traj_df.empty else []

        nade_events.append({
            "entityid": eid, "start_tick": det_tick, "end_tick": det_tick + 128,
            "x": hx, "y": hy, "z": hz,
            "thrower": thrower,
            "throw_x": throw_x, "throw_y": throw_y, "throw_z": throw_z,
            "trajectory": trajectory
        })

    flash_events = []
    for _, row in df_flash_det.iterrows():
        eid = int(row["entityid"])
        det_tick = int(row["tick"])
        fx, fy, fz = float(row["x"]), float(row["y"]), float(row["z"])
        thrower = str(row.get("user_name", ""))
        throw_x, throw_y, throw_z = fx, fy, fz
        thrown = df_grenade_thrown[
            (df_grenade_thrown["weapon"] == "flashbang") &
            (df_grenade_thrown["user_name"] == thrower) &
            (df_grenade_thrown["tick"] <= det_tick)
        ] if not df_grenade_thrown.empty else pd.DataFrame()
        if not thrown.empty:
            best = thrown.iloc[-1]
            throw_x = float(best["user_X"])
            throw_y = float(best["user_Y"])
            throw_z = float(best["user_Z"])
        
        traj_df = df_grenades[(df_grenades["grenade_entity_id"] == eid) & (df_grenades["tick"] <= det_tick) & (df_grenades["tick"] >= det_tick - 1500)]
        trajectory = traj_df[["x", "y"]].values.tolist() if not traj_df.empty else []

        flash_events.append({
            "entityid": eid, "start_tick": det_tick, "end_tick": det_tick + 128,
            "x": fx, "y": fy, "z": fz,
            "thrower": thrower,
            "throw_x": throw_x, "throw_y": throw_y, "throw_z": throw_z,
            "trajectory": trajectory
        })
    
    print(f"[*] Found {len(smoke_events)} smokes, {len(fire_events)} fires, {len(nade_events)} nades, {len(flash_events)} flashes")
    
    molly_damage_ticks = {}
    he_damage_ticks = {}
    for _, row in df_hurt.iterrows():
        tick = int(row["tick"])
        victim = str(row.get("user_name", ""))
        weapon = str(row.get("weapon", ""))
        if weapon == "inferno":
            molly_damage_ticks.setdefault(victim, []).append(tick)
        elif weapon == "hegrenade":
            he_damage_ticks.setdefault(victim, []).append(tick)
    
    os.makedirs(output_dir, exist_ok=True)
    
    props = ["X", "Y", "Z", "health", "armor_value", "team_num",
             "is_alive", "active_weapon_name", "pitch", "yaw",
             "is_defusing", "flash_duration", "CCSPlayerController.CCSPlayerController_InGameMoneyServices.m_iAccount",
             "CCSTeam.m_szClanTeamname"]
    
    running_t_score = 0
    running_ct_score = 0
    
    valid_rounds = []
    for f_tick in freeze_ticks:
        ends = df_end[df_end["tick"] > f_tick]
        if not ends.empty:
            valid_rounds.append((f_tick, ends.iloc[0]))
            
    num_rounds = len(valid_rounds)
    print(f"[*] Found {num_rounds} valid rounds")
    
    # Global maps for accurate stats tracking without halftime math
    player_to_team_name = {}
    player_to_side_per_round = {}

    for round_idx in range(num_rounds):
        round_num = round_idx + 1
        start_tick = valid_rounds[round_idx][0]
        end_row = valid_rounds[round_idx][1]
        
        end_tick = int(end_row["tick"])
        winner = end_row["winner"]
        reason = end_row["reason"]
        
        reason_map = {
            "t_killed": "CTWin" if winner == "CT" else "TerroristsWin",
            "ct_killed": "TerroristsWin" if winner == "T" else "CTWin",
            "bomb_defused": "BombDefused",
            "target_bombed": "TargetBombed",
            "time_ran_out": "TargetSaved",
        }
        end_reason = reason_map.get(reason, reason)
        
        winning_side = winner  # "CT" or "T"
        
        sample_ticks = list(range(start_tick, end_tick + 1, TICK_SAMPLE_RATE))
        if not sample_ticks:
            continue
        
        try:
            df_ticks = parser.parse_ticks(props, ticks=sample_ticks)
            
            # Determine team names dynamically for this round from the first tick
            this_round_t_team = "Terrorists"
            this_round_ct_team = "Counter-Terrorists"
            
            first_tick_df = df_ticks[df_ticks["tick"] == sample_ticks[0]]
            t_players_df = first_tick_df[first_tick_df["team_num"] == 2]
            if not t_players_df.empty:
                val = t_players_df.iloc[0].get("CCSTeam.m_szClanTeamname")
                if isinstance(val, str) and val.strip():
                    this_round_t_team = val.strip()
                    
            ct_players_df = first_tick_df[first_tick_df["team_num"] == 3]
            if not ct_players_df.empty:
                val = ct_players_df.iloc[0].get("CCSTeam.m_szClanTeamname")
                if isinstance(val, str) and val.strip():
                    this_round_ct_team = val.strip()

            t_team_name = this_round_t_team
            ct_team_name = this_round_ct_team
            winning_team = this_round_t_team if winning_side == "T" else this_round_ct_team
            losing_team = this_round_ct_team if winning_side == "T" else this_round_t_team
            
            # Map players to their side and clan name
            for _, r in first_tick_df.iterrows():
                pname = r.get("name")
                if not isinstance(pname, str) or not pname.strip():
                    continue
                pname = pname.strip()
                tid = r.get("team_num")
                clan = r.get("CCSTeam.m_szClanTeamname")
                
                if tid in (2, 3):
                    if pname not in player_to_side_per_round:
                        player_to_side_per_round[pname] = {}
                    player_to_side_per_round[pname][round_num] = "T" if tid == 2 else "CT"
                    
                    if pname not in player_to_team_name:
                        team_n = this_round_t_team if tid == 2 else this_round_ct_team
                        if isinstance(clan, str) and clan.strip():
                            team_n = clan.strip()
                        player_to_team_name[pname] = team_n

            print(f"  [Round {round_num}] ticks {start_tick}-{end_tick} ({len(sample_ticks)} frames) -> {winning_team} won ({end_reason})")

        except Exception as e:
            print(f"  [!] Error parsing ticks for round {round_num}: {e}")
            continue
        
        try:
            records = df_ticks.to_dict("records")
            from collections import defaultdict
            grouped_ticks = defaultdict(list)
            for r in records:
                grouped_ticks[r["tick"]].append(r)
        except Exception:
            grouped_ticks = {}
            
        frames = []
        round_smokes = [s for s in smoke_events if s["start_tick"] <= end_tick and s["end_tick"] >= start_tick]
        round_fires = [f for f in fire_events if f["start_tick"] <= end_tick and f["end_tick"] >= start_tick]
        round_nades = [n for n in nade_events if n["start_tick"] <= end_tick and n["end_tick"] >= start_tick]
        round_flashes = [f for f in flash_events if f["start_tick"] <= end_tick and f["end_tick"] >= start_tick]
        
        for tick_val in sample_ticks:
            if tick_val not in grouped_ticks:
                continue
            
            t_side_players = []
            ct_side_players = []
            t_alive = 0
            ct_alive = 0
            
            for p in grouped_ticks[tick_val]:
                team_num = int(p.get("team_num", 0))
                is_alive = bool(p.get("is_alive", False))
                
                player_name = str(p.get("name", ""))
                
                # Check recent damage
                took_molly = False
                if player_name in molly_damage_ticks:
                    import bisect
                    ticks_list = molly_damage_ticks[player_name]
                    idx = bisect.bisect_right(ticks_list, tick_val)
                    if idx > 0 and (tick_val - ticks_list[idx-1] <= 32):
                        took_molly = True
                            
                took_he = False
                if player_name in he_damage_ticks:
                    import bisect
                    ticks_list = he_damage_ticks[player_name]
                    idx = bisect.bisect_right(ticks_list, tick_val)
                    if idx > 0 and (tick_val - ticks_list[idx-1] <= 320):
                        took_he = True

                player_data = {
                    "steamID": int(p.get("steamid", 0)),
                    "name": player_name,
                    "x": float(p.get("X", 0)),
                    "y": float(p.get("Y", 0)),
                    "z": float(p.get("Z", 0)),
                    "viewX": float(p.get("yaw", 0)),
                    "viewY": float(p.get("pitch", 0)),
                    "hp": int(p.get("health", 0)),
                    "armor": int(p.get("armor_value", 0)),
                    "cash": int(p.get("CCSPlayerController.CCSPlayerController_InGameMoneyServices.m_iAccount", 0)),
                    "activeWeapon": str(p.get("active_weapon_name", "")),
                    "isAlive": is_alive,
                    "isDefusing": bool(p.get("is_defusing", False)),
                    "isBlinded": float(p.get("flash_duration", 0.0)) > 0.0,
                    "tookMollyDamage": took_molly,
                    "tookHEDamage": took_he,
                }
                
                if team_num == 2:  # T side in demo
                    player_data["side"] = "T"
                    t_side_players.append(player_data)
                    if is_alive:
                        t_alive += 1
                elif team_num == 3:  # CT side in demo
                    player_data["side"] = "CT"
                    ct_side_players.append(player_data)
                    if is_alive:
                        ct_alive += 1
            
            elapsed_secs = (tick_val - start_tick) / 64.0
            minutes = int(elapsed_secs // 60)
            secs = int(elapsed_secs % 60)
            clock_time = f"{minutes}:{secs:02d}"
            
            # ── Active smokes at this tick ──
            active_smokes = []
            for s in round_smokes:
                if s["start_tick"] <= tick_val <= s["end_tick"]:
                    active_smokes.append({
                        "entityid": s["entityid"],
                        "x": s["x"], "y": s["y"], "z": s["z"],
                        "throwX": s["throw_x"], "throwY": s["throw_y"], "throwZ": s["throw_z"],
                        "thrower": s["thrower"],
                        "trajectory": s["trajectory"]
                    })
            
            # ── Active fires (molotov/incendiary) at this tick ──
            active_fires = []
            for f in round_fires:
                if f["start_tick"] <= tick_val <= f["end_tick"]:
                    active_fires.append({
                        "entityid": f["entityid"],
                        "x": f["x"], "y": f["y"], "z": f["z"],
                        "throwX": f["throw_x"], "throwY": f["throw_y"], "throwZ": f["throw_z"],
                        "thrower": f["thrower"],
                        "trajectory": f["trajectory"]
                    })
            
            active_nades = []
            for n in round_nades:
                if n["start_tick"] <= tick_val <= n["end_tick"]:
                    active_nades.append({
                        "entityid": n["entityid"],
                        "x": n["x"], "y": n["y"], "z": n["z"],
                        "throwX": n["throw_x"], "throwY": n["throw_y"], "throwZ": n["throw_z"],
                        "thrower": n["thrower"],
                        "startTick": n["start_tick"],
                        "trajectory": n["trajectory"]
                    })

            active_flashes = []
            for f in round_flashes:
                if f["start_tick"] <= tick_val <= f["end_tick"]:
                    active_flashes.append({
                        "entityid": f["entityid"],
                        "x": f["x"], "y": f["y"], "z": f["z"],
                        "throwX": f["throw_x"], "throwY": f["throw_y"], "throwZ": f["throw_z"],
                        "thrower": f["thrower"],
                        "startTick": f["start_tick"],
                        "trajectory": f["trajectory"]
                    })
            
            frame = {
                "tick": tick_val,
                "clockTime": clock_time,
                "t": {
                    "alivePlayers": t_alive,
                    "players": t_side_players
                },
                "ct": {
                    "alivePlayers": ct_alive,
                    "players": ct_side_players
                },
                "smokes": active_smokes,
                "fires": active_fires,
                "nades": active_nades,
                "flashes": active_flashes
            }
            frames.append(frame)
        
        round_json = {
            "roundNum": round_num,
            "mapName": map_name,
            "tTeam": t_team_name,
            "ctTeam": ct_team_name,
            "tScore": running_t_score,
            "ctScore": running_ct_score,
            "winningSide": winning_side,
            "winningTeam": winning_team,
            "losingTeam": losing_team,
            "roundEndReason": end_reason,
            "frames": frames
        }
        
        if winning_team == t_team_name:
            running_t_score += 1
        else:
            running_ct_score += 1
        
        out_file = os.path.join(output_dir, f"round_{round_num}.json")
        with open(out_file, "w") as f:
            json.dump(round_json, f)
        
        file_size_mb = os.path.getsize(out_file) / (1024 * 1024)
        print(f"    -> Wrote {out_file} ({file_size_mb:.1f} MB, {len(frames)} frames)")
    
    print("[*] Extracting match player stats...")
    events = dict(parser.parse_events(["player_death", "player_hurt", "bomb_planted"]))
    
    import analytics_engine
    from analytics_engine import (EconomyEngine, RoundSwingCalculator, Sabermetrics,
                                  MAX_ROUND_SWING_PER_ROUND, TRADE_WINDOW_TICKS,
                                  CREDIT_FINAL_BLOW, CREDIT_FLASH_ASSIST, CREDIT_TRADE_REBATE)
    eco_engine = EconomyEngine()
    rs_calc = RoundSwingCalculator()
    
    def safe_name(val):
        """Convert a demo parser name field to a clean string, or empty string if NaN/None."""
        import math as _math
        if val is None:
            return ""
        if isinstance(val, float) and _math.isnan(val):
            return ""
        s = str(val).strip()
        if s.lower() in ("nan", "none", ""):
            return ""
        return s
    
    player_info = parser.parse_player_info()
    name_to_team = {}
    all_player_names = set()
    for _, row in player_info.iterrows():
        def safe_name_local(val):
            import math as _m
            if val is None or (isinstance(val, float) and _m.isnan(val)): return ""
            s = str(val).strip()
            return "" if s.lower() in ("nan", "none", "") else s
        
        pname = safe_name_local(row.get("name", ""))
        if not pname:
            continue
        all_player_names.add(pname)
        # Fallback if player wasn't active in any round to get tracked
        if pname not in player_to_team_name:
            player_to_team_name[pname] = "Unknown"
    
    name_to_team = player_to_team_name

    def make_empty_stats():
        return {
            "kills": 0, "deaths": 0, "assists": 0, "hs": 0, "fk": 0,
            "dmg": 0, "eco_kpts": 0.0, "rs_impact": 0.0,
            "death_penalty_sum": 0.0,  # eco death penalty accumulator
            "kills_per_round": {},     # {round_num: count}
            "rs_per_round": {},        # {round_num: accumulated ΔP} for capping
        }

    stats = {}
    for pname in all_player_names:
        stats[pname] = make_empty_stats()

    kast_rounds = {p: set() for p in all_player_names}

    round_boundaries = []  # index 0 = round 1
    for idx in range(num_rounds):
        r_start = valid_rounds[idx][0]
        r_end = int(valid_rounds[idx][1]["tick"])
        round_boundaries.append((r_start, r_end))
    
    def tick_to_round(tick):
        """Map a tick to a 1-based round number, or -1 if not in any round."""
        for i, (s, e) in enumerate(round_boundaries):
            if s <= tick <= e:
                return i + 1
        return -1

    def is_player_t_side_in_round(player_name, round_num):
        """Determine if a player is on T side in a given round precisely using tick data."""
        if player_name in player_to_side_per_round and round_num in player_to_side_per_round[player_name]:
            return player_to_side_per_round[player_name][round_num] == "T"
        return False

    if "player_death" in events:
        df_death = events["player_death"]
        df_death = df_death.sort_values(by="tick").reset_index(drop=True)
        
        first_kill_tracker = set()  # rounds that already have a first kill
        
        current_round = -1
        t_alive = 5
        ct_alive = 5
        bomb_planted = False
        
        recent_deaths = []

        for row_idx, row in df_death.iterrows():
            attacker = safe_name(row.get("attacker_name", ""))
            victim = safe_name(row.get("user_name", ""))
            assister = safe_name(row.get("assister_name", ""))
            tick = int(row.get("tick", 0))
            is_hs = bool(row.get("headshot", False))
            weapon = safe_name(row.get("weapon", ""))
            is_flash_assist = bool(row.get("assistedflash", False))
            
            round_num = tick_to_round(tick)
            if round_num == -1:
                continue

            for name in (attacker, victim, assister):
                if name and name not in stats:
                    stats[name] = make_empty_stats()
                    kast_rounds[name] = set()
            
            if round_num != current_round:
                current_round = round_num
                t_alive = 5
                ct_alive = 5
                bomb_planted = False
                recent_deaths = [d for d in recent_deaths if d[2] == round_num]
            
            victim_is_t = is_player_t_side_in_round(victim, round_num) if victim else False
            attacker_is_t = is_player_t_side_in_round(attacker, round_num) if attacker else False
            
            state_before = {'t_alive': t_alive, 'ct_alive': ct_alive, 'bomb_planted': bomb_planted}
            
            if victim_is_t:
                t_alive = max(0, t_alive - 1)
            else:
                ct_alive = max(0, ct_alive - 1)
            
            state_after = {'t_alive': t_alive, 'ct_alive': ct_alive, 'bomb_planted': bomb_planted}
            dp = rs_calc.calculate_delta_p(state_before, state_after)
            
            attacker_tier = eco_engine.classify_weapon_tier(weapon)
            victim_tier = 3  # Default assumption; we don't have victim weapon easily
            
            k_pts = eco_engine.get_duel_multiplier(attacker_tier, victim_tier, attacker_is_t)
            
            abs_dp = abs(dp)
            attacker_dp_share = abs_dp * CREDIT_FINAL_BLOW
            assister_dp_share = 0.0
            
            if is_flash_assist and assister:
                flash_share = abs_dp * CREDIT_FLASH_ASSIST
                attacker_dp_share -= flash_share
                assister_dp_share += flash_share
            
            if assister and not is_flash_assist:
                assister_dp_share = abs_dp * (1.0 - CREDIT_FINAL_BLOW)
            
            if victim:
                stats[victim]["deaths"] += 1
                death_penalty = eco_engine.get_eco_death_penalty(victim_tier, attacker_tier)
                stats[victim]["death_penalty_sum"] += death_penalty
                
            if attacker and attacker != victim:
                stats[attacker]["kills"] += 1
                stats[attacker]["eco_kpts"] += k_pts
                
                if round_num not in stats[attacker]["rs_per_round"]:
                    stats[attacker]["rs_per_round"][round_num] = 0.0
                current_rs = stats[attacker]["rs_per_round"][round_num]
                capped_add = min(attacker_dp_share, MAX_ROUND_SWING_PER_ROUND - current_rs)
                if capped_add > 0:
                    stats[attacker]["rs_per_round"][round_num] += capped_add
                    stats[attacker]["rs_impact"] += capped_add
                
                if round_num not in stats[attacker]["kills_per_round"]:
                    stats[attacker]["kills_per_round"][round_num] = 0
                stats[attacker]["kills_per_round"][round_num] += 1
                
                if is_hs:
                    stats[attacker]["hs"] += 1
                if round_num not in first_kill_tracker:
                    first_kill_tracker.add(round_num)
                    stats[attacker]["fk"] += 1
                
                kast_rounds[attacker].add(round_num)
            
            if assister and assister != attacker and assister != victim:
                stats[assister]["assists"] += 1
                if round_num not in stats[assister]["rs_per_round"]:
                    stats[assister]["rs_per_round"][round_num] = 0.0
                current_rs = stats[assister]["rs_per_round"][round_num]
                capped_add = min(assister_dp_share, MAX_ROUND_SWING_PER_ROUND - current_rs)
                if capped_add > 0:
                    stats[assister]["rs_per_round"][round_num] += capped_add
                    stats[assister]["rs_impact"] += capped_add
                
                kast_rounds[assister].add(round_num)
            
            if attacker and victim:
                for (death_tick, dead_player, death_round) in recent_deaths:
                    if death_round != round_num:
                        continue
                    if (tick - death_tick) > TRADE_WINDOW_TICKS:
                        continue
                    dead_is_t = is_player_t_side_in_round(dead_player, round_num)
                    if dead_is_t == attacker_is_t and dead_player != attacker:
                        kast_rounds[dead_player].add(round_num)
                        rebate = abs_dp * CREDIT_TRADE_REBATE
                        if dead_player in stats:
                            stats[dead_player]["rs_impact"] += rebate
            
            if victim:
                recent_deaths.append((tick, victim, round_num))

    if "player_death" in events:
        df_death = events["player_death"]
        for rnd in range(1, num_rounds + 1):
            r_start, r_end = round_boundaries[rnd - 1]
            round_deaths = df_death[(df_death["tick"] >= r_start) & (df_death["tick"] <= r_end)]
            dead_this_round = set()
            for _, row in round_deaths.iterrows():
                v = safe_name(row.get("user_name", ""))
                if v:
                    dead_this_round.add(v)
            for pname in all_player_names:
                if pname not in dead_this_round:
                    kast_rounds[pname].add(rnd)

    if "player_hurt" in events:
        df_hurt = events["player_hurt"]
        for _, row in df_hurt.iterrows():
            attacker = safe_name(row.get("attacker_name", ""))
            dmg_health = row.get("dmg_health", 0)
            if attacker and dmg_health > 0:
                if attacker not in stats:
                    stats[attacker] = make_empty_stats()
                stats[attacker]["dmg"] += int(dmg_health)

    final_stats = []

    for player, s in stats.items():
        if not player:
            continue
        if player not in all_player_names:
            continue
        team = name_to_team.get(player, "Unknown")
        if team == "Unknown":
            continue
            
        adr = s["dmg"] / num_rounds if num_rounds > 0 else 0
        
        player_kast_count = len(kast_rounds.get(player, set()))
        kast_pct = (player_kast_count / num_rounds) * 100 if num_rounds > 0 else 0
        
        eco_kpts_per_round = s["eco_kpts"] / num_rounds if num_rounds > 0 else 0
        
        base_survival = 1.0 - (s["deaths"] / num_rounds) if num_rounds > 0 else 0.0
        avg_death_penalty = s["death_penalty_sum"] / max(s["deaths"], 1)
        survival_rating = base_survival * (1.0 / avg_death_penalty) if avg_death_penalty > 0 else base_survival
        survival_rating = max(0.0, min(1.0, survival_rating))
        
        kpr_list = [s["kills_per_round"].get(r, 0) for r in range(1, num_rounds + 1)]
        rcs = Sabermetrics.calculate_rcs(kpr_list) if num_rounds > 0 else 0.0
        
        final_stats.append({
            "name": player,
            "team": team,
            "kills": s["kills"],
            "deaths": s["deaths"],
            "assists": s["assists"],
            "hs": s["hs"],
            "fk": s["fk"],
            "adr": round(adr, 1),
            "eco_adj_kpts": round(eco_kpts_per_round, 3),
            "survival_rating": round(survival_rating, 3),
            "round_swing_impact": round(s["rs_impact"], 3),
            "kast_pct": round(min(100.0, kast_pct), 1),
            "rcs": rcs,
            "xrws": 0.0
        })
    
    final_stats.sort(key=lambda p: p["kills"], reverse=True)
        
    stats_out_file = os.path.join(output_dir, "match_stats.json")
    with open(stats_out_file, "w") as f:
        json.dump({"players": final_stats}, f, indent=2)
    print(f"[*] Wrote match_stats.json ({len(final_stats)} players)")
    
    print(f"\n{'Player':>15} {'Team':>12} {'K':>3} {'D':>3} {'A':>3} {'ADR':>6} {'KAST':>6} {'EcoK':>6} {'Swing':>7} {'Surv':>6} {'RCS':>5}")
    print("-" * 95)
    for p in final_stats:
        print(f"{p['name']:>15} {p['team']:>12} {p['kills']:>3} {p['deaths']:>3} {p['assists']:>3} {p['adr']:>6.1f} {p['kast_pct']:>5.1f}% {p['eco_adj_kpts']:>6.3f} {p['round_swing_impact']:>7.3f} {p['survival_rating']:>6.3f} {p['rcs']:>5.3f}")

    elapsed = time.time() - start
    print(f"\n[*] Done! Extracted {num_rounds} rounds in {elapsed:.1f}s")
    print(f"[*] Output: {output_dir}/")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <demo.dem | demos_dir> [output_base_dir]")
        sys.exit(1)
    
    input_path = sys.argv[1]
    base_out_dir = sys.argv[2] if len(sys.argv) > 2 else "extracted_match_data"
    
    if os.path.isdir(input_path):
        dem_files = [os.path.join(input_path, f) for f in os.listdir(input_path) if f.endswith(".dem")]
        print(f"[*] Found {len(dem_files)} demos in {input_path}")
        
        for dem_file in dem_files:
            base = os.path.splitext(os.path.basename(dem_file))[0]
            out_dir = os.path.join(base_out_dir, base)
            
            if os.path.exists(out_dir) and os.path.exists(os.path.join(out_dir, "match_stats.json")):
                print(f"[*] Skipping {dem_file} (already extracted to {out_dir})")
                continue
                
            print(f"[*] Starting extraction for {dem_file}...")
            try:
                extract_demo(dem_file, out_dir)
            except Exception as e:
                print(f"[!] Extraction failed for {dem_file}: {e}")
                import traceback
                traceback.print_exc()
    else:
        base = os.path.splitext(os.path.basename(input_path))[0]
        out_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(base_out_dir, base)
        extract_demo(input_path, out_dir)
