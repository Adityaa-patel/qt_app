#!/usr/bin/env python3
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
    
    # 1. Parse header for map name
    header = parser.parse_header()
    map_name = header.get("map_name", "de_ancient")
    print(f"[*] Map: {map_name}")
    
    # 2. Parse round boundaries
    df_freeze = parser.parse_event("round_freeze_end")
    df_end = parser.parse_event("round_end", other=["winner", "reason"])
    
    freeze_ticks = df_freeze["tick"].tolist()
    
    num_rounds = min(len(freeze_ticks), len(df_end))
    print(f"[*] Found {num_rounds} rounds")
    
    # 3. Parse player info for team mapping
    player_info = parser.parse_player_info()
    # team_number: 2 = T, 3 = CT  (in CS2 demo format)
    team_map = {}
    for _, row in player_info.iterrows():
        team_map[row["steamid"]] = {
            "name": row["name"],
            "team_number": row["team_number"]
        }
    
    # Determine team names from player names
    t_players = [v["name"] for v in team_map.values() if v["team_number"] == 2]
    ct_players = [v["name"] for v in team_map.values() if v["team_number"] == 3]
    
    # Extract team names from filename (e.g. spirit-vs-falcons-m1-anubis.dem -> Spirit, Falcons)
    filename = os.path.basename(dem_path)
    t_team_name = None
    ct_team_name = None
    
    # Try to parse team1-vs-team2 format
    if "-vs-" in filename:
        parts = filename.split("-vs-")
        team1 = parts[0].replace("-", " ").title()
        # Find end of team2 (before map/match number)
        team2_str = parts[1].split("-m")[0] if "-m" in parts[1] else parts[1].split("-")[0]
        team2 = team2_str.replace("-", " ").title()
        
        t_team_name = team1
        ct_team_name = team2
    else:
        # Attempt to find common prefixes or clan tags
        import re
        from collections import Counter
        
        def extract_common_tag(players):
            tags = []
            for p in players:
                # Match [TAG], -TAG-, or TAG |  at start of name
                m = re.match(r'^\[?(.*?)\]?\s+[|\-]?\s*', p)
                if m and len(m.group(1)) >= 2:
                    tags.append(m.group(1).strip())
            if tags:
                most_common = Counter(tags).most_common(1)
                if most_common[0][1] >= 2: # At least 2 players share the tag
                    return most_common[0][0]
            return None
            
        t_tag = extract_common_tag(t_players)
        ct_tag = extract_common_tag(ct_players)
        
        t_team_name = t_tag if t_tag else "Terrorists"
        ct_team_name = ct_tag if ct_tag else "Counter-Terrorists"
    
    print(f"[*] T side: {t_team_name} ({', '.join(t_players)})")
    print(f"[*] CT side: {ct_team_name} ({', '.join(ct_players)})")
    
    # 4. Parse kill events for enrichment
    df_kills = parser.parse_event("player_death", player=["X", "Y", "Z"], other=["attacker_name", "weapon"])
    
    # 5. Extract tick data per round
    os.makedirs(output_dir, exist_ok=True)
    
    props = ["X", "Y", "Z", "health", "armor_value", "team_num",
             "is_alive", "active_weapon_name", "pitch", "yaw",
             "is_defusing", "is_blinded"]
    
    # Running score counters
    running_t_score = 0
    running_ct_score = 0
    
    valid_rounds = []
    for f_tick in freeze_ticks:
        ends = df_end[df_end["tick"] > f_tick]
        if not ends.empty:
            valid_rounds.append((f_tick, ends.iloc[0]))
            
    num_rounds = len(valid_rounds)
    print(f"[*] Found {num_rounds} valid rounds")
    
    for round_idx in range(num_rounds):
        round_num = round_idx + 1
        start_tick = valid_rounds[round_idx][0]
        end_row = valid_rounds[round_idx][1]
        
        end_tick = int(end_row["tick"])
        winner = end_row["winner"]
        reason = end_row["reason"]
        
        # Map reason to awpy-compatible names
        reason_map = {
            "t_killed": "TerroristsWin" if winner == "CT" else "CTWin",
            "ct_killed": "TerroristsWin" if winner == "T" else "CTWin",
            "bomb_defused": "BombDefused",
            "target_bombed": "TargetBombed",
            "time_ran_out": "TargetSaved",
        }
        end_reason = reason_map.get(reason, reason)
        
        winning_side = winner  # "CT" or "T"
        
        # Teams swap sides at half-time (round 13)
        if round_num < 13:
            # First half: T side = t_team_name, CT side = ct_team_name
            winning_team = t_team_name if winning_side == "T" else ct_team_name
            losing_team = ct_team_name if winning_side == "T" else t_team_name
        else:
            # Second half: sides swap! T side = ct_team_name, CT side = t_team_name
            winning_team = ct_team_name if winning_side == "T" else t_team_name
            losing_team = t_team_name if winning_side == "T" else ct_team_name
        
        # Generate tick sample list
        sample_ticks = list(range(start_tick, end_tick + 1, TICK_SAMPLE_RATE))
        if not sample_ticks:
            continue
        
        print(f"  [Round {round_num}] ticks {start_tick}-{end_tick} ({len(sample_ticks)} frames) -> {winning_team} won ({end_reason})")
        
        # Parse tick data for this round
        try:
            df_ticks = parser.parse_ticks(props, ticks=sample_ticks)
        except Exception as e:
            print(f"  [!] Error parsing ticks for round {round_num}: {e}")
            continue
        
        # Build frames
        frames = []
        for tick_val in sample_ticks:
            tick_data = df_ticks[df_ticks["tick"] == tick_val]
            if tick_data.empty:
                continue
            
            t_side_players = []
            ct_side_players = []
            t_alive = 0
            ct_alive = 0
            
            for _, p in tick_data.iterrows():
                team_num = int(p.get("team_num", 0))
                is_alive = bool(p.get("is_alive", False))
                
                player_data = {
                    "steamID": int(p.get("steamid", 0)),
                    "name": str(p.get("name", "")),
                    "x": float(p.get("X", 0)),
                    "y": float(p.get("Y", 0)),
                    "z": float(p.get("Z", 0)),
                    "viewX": float(p.get("yaw", 0)),
                    "viewY": float(p.get("pitch", 0)),
                    "hp": int(p.get("health", 0)),
                    "armor": int(p.get("armor_value", 0)),
                    "activeWeapon": str(p.get("active_weapon_name", "")),
                    "isAlive": is_alive,
                    "isDefusing": bool(p.get("is_defusing", False)),
                    "isBlinded": bool(p.get("is_blinded", False)),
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
            
            # Calculate clock time approximation
            elapsed_secs = (tick_val - start_tick) / 64.0
            minutes = int(elapsed_secs // 60)
            secs = int(elapsed_secs % 60)
            clock_time = f"{minutes}:{secs:02d}"
            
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
                }
            }
            frames.append(frame)
        
        # Build round JSON (matches our C++ parseJsonSingleRound format)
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
        
        # Increment score for the winning TEAM (not side, since sides swap at half)
        if winning_team == t_team_name:
            running_t_score += 1
        else:
            running_ct_score += 1
        
        # Write JSON
        out_file = os.path.join(output_dir, f"round_{round_num}.json")
        with open(out_file, "w") as f:
            json.dump(round_json, f)
        
        file_size_mb = os.path.getsize(out_file) / (1024 * 1024)
        print(f"    -> Wrote {out_file} ({file_size_mb:.1f} MB, {len(frames)} frames)")
    
    # 6. Extract Match Stats
    print("[*] Extracting match player stats...")
    events = dict(parser.parse_events(["player_death", "player_hurt", "bomb_planted"]))
    
    import analytics_engine
    from analytics_engine import (EconomyEngine, RoundSwingCalculator, Sabermetrics,
                                  MAX_ROUND_SWING_PER_ROUND, TRADE_WINDOW_TICKS,
                                  CREDIT_FINAL_BLOW, CREDIT_FLASH_ASSIST, CREDIT_TRADE_REBATE)
    eco_engine = EconomyEngine()
    rs_calc = RoundSwingCalculator()
    
    # Helper: safely convert demo parser values to string, filtering NaN/None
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
    
    # Create name -> team mapping (team_number 2=T, 3=CT in first half)
    player_info = parser.parse_player_info()
    name_to_team = {}
    name_to_team_num = {}
    all_player_names = set()
    for _, row in player_info.iterrows():
        pname = safe_name(row.get("name", ""))
        if not pname:
            continue
        t_id = row["team_number"]
        name_to_team[pname] = t_team_name if t_id == 2 else ct_team_name
        name_to_team_num[pname] = t_id
        all_player_names.add(pname)

    # Initialize stats dict for all known players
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

    # KAST tracking: per-round sets for each player
    # kast_rounds[player] = set of round numbers where player had K, A, S, or T
    kast_rounds = {p: set() for p in all_player_names}

    # Build round boundary lookup: list of (start_tick, end_tick) indexed by round_num (1-based)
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
        """Determine if a player is on T side in a given round (sides swap at round 13)."""
        base_team_num = name_to_team_num.get(player_name, 0)
        if round_num <= 12:
            return base_team_num == 2  # team_num 2 = T in first half
        else:
            return base_team_num == 3  # team_num 3 was CT, now on T side

    # ── Process Kill Events ──
    if "player_death" in events:
        df_death = events["player_death"]
        df_death = df_death.sort_values(by="tick").reset_index(drop=True)
        
        first_kill_tracker = set()  # rounds that already have a first kill
        
        # Track alive counts and bomb state per round
        current_round = -1
        t_alive = 5
        ct_alive = 5
        bomb_planted = False
        
        # Recent deaths for trade detection: list of (tick, victim_name, round_num)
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

            # Ensure stats entries exist (for players not in player_info, e.g. coaches)
            for name in (attacker, victim, assister):
                if name and name not in stats:
                    stats[name] = make_empty_stats()
                    kast_rounds[name] = set()
            
            # Reset alive counts on round change
            if round_num != current_round:
                current_round = round_num
                t_alive = 5
                ct_alive = 5
                bomb_planted = False
                recent_deaths = [d for d in recent_deaths if d[2] == round_num]
            
            # Determine sides
            victim_is_t = is_player_t_side_in_round(victim, round_num) if victim else False
            attacker_is_t = is_player_t_side_in_round(attacker, round_num) if attacker else False
            
            # ── Round Swing (ΔP) calculation ──
            state_before = {'t_alive': t_alive, 'ct_alive': ct_alive, 'bomb_planted': bomb_planted}
            
            if victim_is_t:
                t_alive = max(0, t_alive - 1)
            else:
                ct_alive = max(0, ct_alive - 1)
            
            state_after = {'t_alive': t_alive, 'ct_alive': ct_alive, 'bomb_planted': bomb_planted}
            dp = rs_calc.calculate_delta_p(state_before, state_after)
            
            # ── Economy Tier Classification ──
            attacker_tier = eco_engine.classify_weapon_tier(weapon)
            victim_tier = 3  # Default assumption; we don't have victim weapon easily
            
            k_pts = eco_engine.get_duel_multiplier(attacker_tier, victim_tier, attacker_is_t)
            
            # ── Credit Distribution (Module 2.3) ──
            abs_dp = abs(dp)
            attacker_dp_share = abs_dp * CREDIT_FINAL_BLOW
            assister_dp_share = 0.0
            
            if is_flash_assist and assister:
                flash_share = abs_dp * CREDIT_FLASH_ASSIST
                attacker_dp_share -= flash_share
                assister_dp_share += flash_share
            
            if assister and not is_flash_assist:
                # Damage assist gets proportional share of remaining
                assister_dp_share = abs_dp * (1.0 - CREDIT_FINAL_BLOW)
            
            # ── Apply stats ──
            if victim:
                stats[victim]["deaths"] += 1
                # Eco death penalty: Tier 1/2 killed by Tier 5/6
                death_penalty = eco_engine.get_eco_death_penalty(victim_tier, attacker_tier)
                stats[victim]["death_penalty_sum"] += death_penalty
                
            if attacker and attacker != victim:
                stats[attacker]["kills"] += 1
                stats[attacker]["eco_kpts"] += k_pts
                
                # Round swing with per-round cap
                if round_num not in stats[attacker]["rs_per_round"]:
                    stats[attacker]["rs_per_round"][round_num] = 0.0
                current_rs = stats[attacker]["rs_per_round"][round_num]
                capped_add = min(attacker_dp_share, MAX_ROUND_SWING_PER_ROUND - current_rs)
                if capped_add > 0:
                    stats[attacker]["rs_per_round"][round_num] += capped_add
                    stats[attacker]["rs_impact"] += capped_add
                
                # Kills per round tracking
                if round_num not in stats[attacker]["kills_per_round"]:
                    stats[attacker]["kills_per_round"][round_num] = 0
                stats[attacker]["kills_per_round"][round_num] += 1
                
                if is_hs:
                    stats[attacker]["hs"] += 1
                if round_num not in first_kill_tracker:
                    first_kill_tracker.add(round_num)
                    stats[attacker]["fk"] += 1
                
                # KAST: attacker got a Kill this round
                kast_rounds[attacker].add(round_num)
            
            if assister and assister != attacker and assister != victim:
                stats[assister]["assists"] += 1
                # Round swing credit for assister
                if round_num not in stats[assister]["rs_per_round"]:
                    stats[assister]["rs_per_round"][round_num] = 0.0
                current_rs = stats[assister]["rs_per_round"][round_num]
                capped_add = min(assister_dp_share, MAX_ROUND_SWING_PER_ROUND - current_rs)
                if capped_add > 0:
                    stats[assister]["rs_per_round"][round_num] += capped_add
                    stats[assister]["rs_impact"] += capped_add
                
                # KAST: assister got an Assist this round
                kast_rounds[assister].add(round_num)
            
            # ── Trade Detection (Module 2.3) ──
            # If this kill happened within TRADE_WINDOW of a teammate's death, 
            # the dead teammate gets a "Traded" KAST credit
            if attacker and victim:
                for (death_tick, dead_player, death_round) in recent_deaths:
                    if death_round != round_num:
                        continue
                    if (tick - death_tick) > TRADE_WINDOW_TICKS:
                        continue
                    # dead_player was on the same team as attacker (attacker traded for them)
                    dead_is_t = is_player_t_side_in_round(dead_player, round_num)
                    if dead_is_t == attacker_is_t and dead_player != attacker:
                        kast_rounds[dead_player].add(round_num)
                        # Trade rebate: award CREDIT_TRADE_REBATE of this kill's ΔP back
                        rebate = abs_dp * CREDIT_TRADE_REBATE
                        if dead_player in stats:
                            stats[dead_player]["rs_impact"] += rebate
            
            # Record this death for future trade detection
            if victim:
                recent_deaths.append((tick, victim, round_num))

    # ── Survival KAST ──
    # Players who survived a round (didn't die) get KAST credit for that round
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
            # Everyone who didn't die survived
            for pname in all_player_names:
                if pname not in dead_this_round:
                    kast_rounds[pname].add(rnd)

    # ── Process Damage for ADR ──
    if "player_hurt" in events:
        df_hurt = events["player_hurt"]
        for _, row in df_hurt.iterrows():
            attacker = safe_name(row.get("attacker_name", ""))
            dmg_health = row.get("dmg_health", 0)
            if attacker and dmg_health > 0:
                if attacker not in stats:
                    stats[attacker] = make_empty_stats()
                stats[attacker]["dmg"] += int(dmg_health)

    # ── Build final stats output ──
    final_stats = []

    for player, s in stats.items():
        if not player:
            continue
        # Skip players not in the actual match roster
        if player not in all_player_names:
            continue
        team = name_to_team.get(player, "Unknown")
        if team == "Unknown":
            continue
            
        adr = s["dmg"] / num_rounds if num_rounds > 0 else 0
        
        # KAST%: percentage of rounds with Kill, Assist, Survived, or Traded
        player_kast_count = len(kast_rounds.get(player, set()))
        kast_pct = (player_kast_count / num_rounds) * 100 if num_rounds > 0 else 0
        
        # eco_adj_kpts: normalized per round as spec requires (Module 3 - 25% weight)
        eco_kpts_per_round = s["eco_kpts"] / num_rounds if num_rounds > 0 else 0
        
        # Survival rating with eco death penalty
        base_survival = 1.0 - (s["deaths"] / num_rounds) if num_rounds > 0 else 0.0
        avg_death_penalty = s["death_penalty_sum"] / max(s["deaths"], 1)
        survival_rating = base_survival * (1.0 / avg_death_penalty) if avg_death_penalty > 0 else base_survival
        survival_rating = max(0.0, min(1.0, survival_rating))
        
        # RCS: standard deviation of kill distribution across all rounds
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
    
    # Sort by kills descending for readability
    final_stats.sort(key=lambda p: p["kills"], reverse=True)
        
    stats_out_file = os.path.join(output_dir, "match_stats.json")
    with open(stats_out_file, "w") as f:
        json.dump({"players": final_stats}, f, indent=2)
    print(f"[*] Wrote match_stats.json ({len(final_stats)} players)")
    
    # Print summary table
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
        # Scan directory for demos
        dem_files = [os.path.join(input_path, f) for f in os.listdir(input_path) if f.endswith(".dem")]
        print(f"[*] Found {len(dem_files)} demos in {input_path}")
        
        for dem_file in dem_files:
            base = os.path.splitext(os.path.basename(dem_file))[0]
            out_dir = os.path.join(base_out_dir, base)
            
            # Skip if already extracted
            if os.path.exists(out_dir) and os.path.exists(os.path.join(out_dir, "round_1.json")):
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
        # Single file
        base = os.path.splitext(os.path.basename(input_path))[0]
        out_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(base_out_dir, base)
        extract_demo(input_path, out_dir)
