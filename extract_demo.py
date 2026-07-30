"""
Extract CS2 demo data into a DuckDB database (cs2_analytics.duckdb).
Single Source of Truth Architecture:
- Stores 100% full native 64Hz/128Hz tick precision during active round play
- Discards freeze-time ticks, post-round ticks, and dead/spectating players
- Captures 3D velocity vectors, line-of-sight spotted state, nav-mesh place names,
  Time-to-Damage (TTD), and First-Bullet Accuracy (FBA) metrics without JSON overhead.
- Skips already-extracted demos based on file size fingerprint to avoid re-parsing.
- Supports --force flag to re-extract a specific demo even if it already exists.

Usage:
  python3 extract_demo.py <demo_file.dem | demo_dir> [db_path]
  python3 extract_demo.py <demo_file.dem> --force          # Re-extract even if exists
  python3 extract_demo.py demos/                           # Batch extract all .dem files
"""

import sys
import os
import time
import math
import hashlib
import duckdb
import pandas as pd
import numpy as np
from demoparser2 import DemoParser

DEFAULT_DB_PATH = "tmp_folder/cs2_analytics.duckdb"

TICK_PROPS = [
    "X", "Y", "Z",
    "velocity_X", "velocity_Y", "velocity_Z",
    "m_bSpotted", "last_place_name",
    "health", "armor_value", "team_num",
    "is_alive", "active_weapon_name", "pitch", "yaw",
    "is_defusing", "flash_duration",
    "CCSPlayerController.CCSPlayerController_InGameMoneyServices.m_iAccount",
    "CCSTeam.m_szClanTeamname"
]

COLUMN_RENAME = {
    "X": "x", "Y": "y", "Z": "z",
    "velocity_X": "velocity_x", "velocity_Y": "velocity_y", "velocity_Z": "velocity_z",
    "health": "hp", "armor_value": "armor",
    "CCSPlayerController.CCSPlayerController_InGameMoneyServices.m_iAccount": "cash",
    "active_weapon_name": "active_weapon"
}

# column order
TICK_COLUMNS = [
    "match_id", "round_num", "tick", "steamid", "name", "team_num", "side",
    "x", "y", "z", "velocity_x", "velocity_y", "velocity_z",
    "pitch", "yaw", "hp", "armor", "cash", "active_weapon",
    "is_alive", "is_defusing", "flash_duration", "is_spotted", "place_name"
]

ROUND_END_REASONS = {
    "t_killed": "CTWin", "ct_killed": "TerroristsWin",
    "bomb_defused": "BombDefused", "target_bombed": "TargetBombed",
    "time_ran_out": "TargetSaved"
}



def init_duckdb_schema(conn):
    """Create all analytical tables if they don't already exist."""
    conn.execute("""
        CREATE TABLE IF NOT EXISTS matches (
            match_id VARCHAR PRIMARY KEY,
            map_name VARCHAR,
            demo_filename VARCHAR,
            demo_size_bytes BIGINT,
            num_rounds INTEGER,
            t_score INTEGER,
            ct_score INTEGER,
            parsed_at TIMESTAMP
        )
    """)

    conn.execute("""
        CREATE TABLE IF NOT EXISTS rounds (
            match_id VARCHAR,
            round_num INTEGER,
            start_tick BIGINT,
            end_tick BIGINT,
            winning_side VARCHAR,
            winning_team VARCHAR,
            losing_team VARCHAR,
            round_end_reason VARCHAR,
            PRIMARY KEY (match_id, round_num)
        )
    """)

    conn.execute("""
        CREATE TABLE IF NOT EXISTS ticks (
            match_id VARCHAR,
            round_num INTEGER,
            tick BIGINT,
            steamid BIGINT,
            name VARCHAR,
            team_num INTEGER,
            side VARCHAR,
            x DOUBLE,
            y DOUBLE,
            z DOUBLE,
            velocity_x DOUBLE,
            velocity_y DOUBLE,
            velocity_z DOUBLE,
            pitch DOUBLE,
            yaw DOUBLE,
            hp INTEGER,
            armor INTEGER,
            cash INTEGER,
            active_weapon VARCHAR,
            is_alive BOOLEAN,
            is_defusing BOOLEAN,
            flash_duration DOUBLE,
            is_spotted BOOLEAN,
            place_name VARCHAR
        )
    """)

    conn.execute("""
        CREATE TABLE IF NOT EXISTS events (
            match_id VARCHAR,
            round_num INTEGER,
            event_type VARCHAR,
            tick BIGINT,
            user_name VARCHAR,
            user_steamid BIGINT,
            attacker_name VARCHAR,
            attacker_steamid BIGINT,
            assister_name VARCHAR,
            weapon VARCHAR,
            dmg_health INTEGER,
            dmg_armor INTEGER,
            hitgroup INTEGER,
            headshot BOOLEAN,
            assistedflash BOOLEAN,
            site VARCHAR,
            x DOUBLE,
            y DOUBLE,
            z DOUBLE
        )
    """)

    conn.execute("""
        CREATE TABLE IF NOT EXISTS player_match_stats (
            match_id VARCHAR,
            name VARCHAR,
            team VARCHAR,
            kills INTEGER,
            deaths INTEGER,
            assists INTEGER,
            hs INTEGER,
            fk INTEGER,
            adr DOUBLE,
            eco_adj_kpts DOUBLE,
            survival_rating DOUBLE,
            round_swing_impact DOUBLE,
            kast_pct DOUBLE,
            rcs DOUBLE,
            PRIMARY KEY (match_id, name)
        )
    """)

    # Ensure the matches table has the newer columns (demo_filename, demo_size_bytes)
    # for databases created by earlier versions of this script.
    try:
        conn.execute("SELECT demo_filename FROM matches LIMIT 0")
    except Exception:
        conn.execute("ALTER TABLE matches ADD COLUMN demo_filename VARCHAR DEFAULT ''")
    try:
        conn.execute("SELECT demo_size_bytes FROM matches LIMIT 0")
    except Exception:
        conn.execute("ALTER TABLE matches ADD COLUMN demo_size_bytes BIGINT DEFAULT 0")


# ── Helpers ───────────────────────────────────────────────────────────────

def safe_str(val):
    """Convert a value to a clean string, returning '' for NaN/None."""
    if val is None or (isinstance(val, float) and math.isnan(val)):
        return ""
    s = str(val).strip()
    return "" if s.lower() in ("nan", "none", "") else s

def safe_int(val, default=0):
    try:
        if val is None or (isinstance(val, float) and math.isnan(val)):
            return default
        return int(val)
    except (ValueError, TypeError):
        return default

def safe_float(val, default=0.0):
    try:
        if val is None or (isinstance(val, float) and math.isnan(val)):
            return default
        return float(val)
    except (ValueError, TypeError):
        return default

def parse_event_safe(parser, event_name, **kwargs):
    """Parse a game event, returning an empty DataFrame on any failure."""
    try:
        res = parser.parse_event(event_name, **kwargs)
        return pd.DataFrame() if isinstance(res, list) else res
    except Exception:
        return pd.DataFrame()

def is_match_already_extracted(db_path, match_id, demo_size_bytes):
    """
    Check if this exact demo file has already been extracted into DuckDB.
    Uses match_id + file size as a fast fingerprint to detect changes.
    Returns True if the match exists and the file size matches (no re-parse needed).
    """
    if not os.path.exists(db_path):
        return False
    try:
        conn = duckdb.connect(db_path, read_only=True)
        result = conn.execute(
            "SELECT demo_size_bytes FROM matches WHERE match_id = ?", [match_id]
        ).fetchone()
        conn.close()
        if result is None:
            return False
        return result[0] == demo_size_bytes
    except Exception:
        # Table/column doesn't exist yet (first run or old schema) — not extracted
        try:
            conn.close()
        except Exception:
            pass
        return False


# ── Core Extraction ──────────────────────────────────────────────────────

def extract_demo_to_duckdb(dem_path, db_path=DEFAULT_DB_PATH, force=False, skip_analytics=False):
    """
    Parse a single CS2 .dem file and write all data into DuckDB.
    Skips extraction if the demo was already parsed (same file size) unless force=True.
    """
    match_id = os.path.splitext(os.path.basename(dem_path))[0]
    demo_size = os.path.getsize(dem_path)
    demo_filename = os.path.basename(dem_path)

    # ── Skip Check ──
    if not force and is_match_already_extracted(db_path, match_id, demo_size):
        print(f"[SKIP] '{match_id}' already extracted ({demo_size / (1024*1024):.0f} MB, same file). Use --force to re-extract.")
        return

    print(f"[*] Extracting (64Hz): {demo_filename} ({demo_size / (1024*1024):.0f} MB) -> '{match_id}'")
    t_start = time.time()

    parser = DemoParser(dem_path)
    header = parser.parse_header()
    map_name = header.get("map_name", "de_unknown")

    # ── Round Structure ──
    df_freeze = parser.parse_event("round_freeze_end")
    df_end = parser.parse_event("round_end", other=["winner", "reason"])

    if df_freeze.empty or df_end.empty:
        print(f"  [!] No round events found — corrupt or warmup-only demo?")
        return

    freeze_ticks = df_freeze["tick"].tolist()
    valid_rounds = []
    for f_tick in freeze_ticks:
        ends = df_end[df_end["tick"] > f_tick]
        if not ends.empty:
            valid_rounds.append((f_tick, ends.iloc[0]))

    num_rounds = len(valid_rounds)
    if num_rounds == 0:
        print(f"  [!] 0 valid rounds found — skipping.")
        return
    print(f"  Map: {map_name} | {num_rounds} rounds")

    # ── Parse All Ticks At Once ──
    print(f"  Parsing ticks...", end="", flush=True)
    t_tick_start = time.time()
    try:
        df_ticks_raw = parser.parse_ticks(TICK_PROPS)
    except Exception as e:
        print(f"\n  [!] Tick parse error: {e}")
        df_ticks_raw = pd.DataFrame()
    print(f" {len(df_ticks_raw)} raw rows in {time.time() - t_tick_start:.1f}s")

    # ── Process Rounds ──
    player_to_team_name = {}
    player_to_side_per_round = {}
    rounds_records = []
    all_ticks_dfs = []
    running_t_score = 0
    running_ct_score = 0

    for round_idx in range(num_rounds):
        round_num = round_idx + 1
        start_tick = valid_rounds[round_idx][0]
        end_row = valid_rounds[round_idx][1]
        end_tick = int(end_row["tick"])
        winner = str(end_row.get("winner", ""))
        reason = str(end_row.get("reason", ""))
        end_reason = ROUND_END_REASONS.get(reason, reason)

        # Slice ticks for this round only (freeze-end to round-end)
        if not df_ticks_raw.empty:
            mask = (df_ticks_raw["tick"] >= start_tick) & (df_ticks_raw["tick"] <= end_tick)
            r_ticks = df_ticks_raw.loc[mask].copy()
        else:
            r_ticks = pd.DataFrame()

        # Determine team clan names from the first tick of each round
        t_team = "Terrorists"
        ct_team = "Counter-Terrorists"

        if not r_ticks.empty:
            first_tick_val = r_ticks["tick"].min()
            first_df = r_ticks[r_ticks["tick"] == first_tick_val]

            t_rows = first_df[first_df["team_num"] == 2]
            if not t_rows.empty:
                val = safe_str(t_rows.iloc[0].get("CCSTeam.m_szClanTeamname"))
                if val: t_team = val

            ct_rows = first_df[first_df["team_num"] == 3]
            if not ct_rows.empty:
                val = safe_str(ct_rows.iloc[0].get("CCSTeam.m_szClanTeamname"))
                if val: ct_team = val

            for _, row in first_df.iterrows():
                pname = safe_str(row.get("name"))
                tid = safe_int(row.get("team_num"))
                if pname and tid in (2, 3):
                    player_to_side_per_round.setdefault(pname, {})[round_num] = "T" if tid == 2 else "CT"
                    if pname not in player_to_team_name:
                        player_to_team_name[pname] = t_team if tid == 2 else ct_team

        winning_team = t_team if winner == "T" else ct_team
        losing_team = ct_team if winner == "T" else t_team

        rounds_records.append({
            "match_id": match_id, "round_num": round_num,
            "start_tick": start_tick, "end_tick": end_tick,
            "winning_side": winner, "winning_team": winning_team,
            "losing_team": losing_team, "round_end_reason": end_reason
        })

        if winner == "T":
            running_t_score += 1
        else:
            running_ct_score += 1

        # Drop dead/spectating players, keep only alive players at full 64Hz
        if not r_ticks.empty:
            r_ticks = r_ticks[r_ticks["is_alive"] == True].copy()
            if not r_ticks.empty:
                r_ticks["match_id"] = match_id
                r_ticks["round_num"] = round_num
                r_ticks["side"] = r_ticks["team_num"].map({2: "T", 3: "CT"}).fillna("Spec")

                # Spotted state (handle None/NaN safely)
                if "m_bSpotted" in r_ticks.columns:
                    r_ticks["is_spotted"] = r_ticks["m_bSpotted"].eq(True)
                else:
                    r_ticks["is_spotted"] = False

                # Place name
                if "last_place_name" in r_ticks.columns:
                    r_ticks["place_name"] = r_ticks["last_place_name"].fillna("").astype(str)
                else:
                    r_ticks["place_name"] = ""

                r_ticks.rename(columns=COLUMN_RENAME, inplace=True)

                # Fill any missing columns with safe defaults
                for c in TICK_COLUMNS:
                    if c not in r_ticks.columns:
                        if c in ("steamid", "team_num", "hp", "armor", "cash"):
                            r_ticks[c] = 0
                        elif c in ("name", "active_weapon", "place_name", "side", "match_id"):
                            r_ticks[c] = ""
                        else:
                            r_ticks[c] = False

                all_ticks_dfs.append(r_ticks[TICK_COLUMNS])

    # Combine all round DataFrames
    df_ticks_out = pd.concat(all_ticks_dfs, ignore_index=True) if all_ticks_dfs else pd.DataFrame()

    # ── Extract Events ──
    print(f"  Extracting events...", end="", flush=True)
    t_evt_start = time.time()
    events_records = []

    # Build a fast tick→round lookup using sorted boundaries
    round_boundaries = [(r["start_tick"], r["end_tick"], r["round_num"]) for r in rounds_records]
    round_boundaries.sort()

    def tick_to_round(tick):
        import bisect
        idx = bisect.bisect_right(round_boundaries, (tick,)) - 1
        if idx < 0:
            # Check the first round
            s, e, rn = round_boundaries[0]
            return rn if s <= tick <= e else -1
        s, e, rn = round_boundaries[idx]
        if s <= tick <= e:
            return rn
        # Check next boundary in case tick falls between
        if idx + 1 < len(round_boundaries):
            s2, e2, rn2 = round_boundaries[idx + 1]
            if s2 <= tick <= e2:
                return rn2
        return -1

    df_deaths = parse_event_safe(parser, "player_death", player=["X", "Y", "Z"],
                                  other=["attacker_name", "weapon", "headshot", "hitgroup"])
    df_hurts = parse_event_safe(parser, "player_hurt",
                                 other=["attacker_name", "dmg_health", "dmg_armor", "hitgroup", "weapon"])
    df_fires = parse_event_safe(parser, "weapon_fire")
    df_bombs = parse_event_safe(parser, "bomb_planted", other=["site"])

    def _append_event(evt_type, row, extra=None):
        """Helper to build an event record with sensible defaults."""
        tk = safe_int(row.get("tick"))
        rec = {
            "match_id": match_id, "round_num": tick_to_round(tk),
            "event_type": evt_type, "tick": tk,
            "user_name": safe_str(row.get("user_name")),
            "user_steamid": safe_int(row.get("user_steamid")),
            "attacker_name": safe_str(row.get("attacker_name")),
            "attacker_steamid": safe_int(row.get("attacker_steamid")),
            "assister_name": safe_str(row.get("assister_name")),
            "weapon": safe_str(row.get("weapon")),
            "dmg_health": safe_int(row.get("dmg_health")),
            "dmg_armor": safe_int(row.get("dmg_armor")),
            "hitgroup": safe_int(row.get("hitgroup")),
            "headshot": bool(row.get("headshot", False)),
            "assistedflash": bool(row.get("assistedflash", False)),
            "site": "", "x": 0.0, "y": 0.0, "z": 0.0
        }
        if extra:
            rec.update(extra)
        events_records.append(rec)

    if not df_deaths.empty:
        for _, r in df_deaths.iterrows():
            _append_event("player_death", r, {
                "x": safe_float(r.get("user_X")),
                "y": safe_float(r.get("user_Y")),
                "z": safe_float(r.get("user_Z"))
            })

    if not df_hurts.empty:
        for _, r in df_hurts.iterrows():
            _append_event("player_hurt", r)

    if not df_fires.empty:
        for _, r in df_fires.iterrows():
            _append_event("weapon_fire", r, {
                "attacker_name": safe_str(r.get("user_name")),
                "attacker_steamid": safe_int(r.get("user_steamid"))
            })

    if not df_bombs.empty:
        for _, r in df_bombs.iterrows():
            _append_event("bomb_planted", r, {
                "attacker_name": "", "attacker_steamid": 0,
                "weapon": "c4", "site": safe_str(r.get("site"))
            })

    print(f" {len(events_records)} events in {time.time() - t_evt_start:.1f}s")

    # ── Player Match Stats ──
    print(f"  Computing player stats...", end="", flush=True)
    all_player_names = set(player_to_team_name.keys())

    def _make_stats():
        return {"kills": 0, "deaths": 0, "assists": 0, "hs": 0, "fk": 0, "dmg": 0,
                "eco_kpts": 0.0, "rs_impact": 0.0, "death_penalty_sum": 0.0,
                "kills_per_round": {}, "rs_per_round": {}}

    stats = {p: _make_stats() for p in all_player_names}
    kast_rounds = {p: set() for p in all_player_names}

    if not df_deaths.empty:
        first_kill_tracker = set()
        for _, row in df_deaths.sort_values("tick").iterrows():
            attacker = safe_str(row.get("attacker_name"))
            victim = safe_str(row.get("user_name"))
            assister = safe_str(row.get("assister_name"))
            tick = safe_int(row.get("tick"))
            is_hs = bool(row.get("headshot", False))
            r_num = tick_to_round(tick)
            if r_num == -1: continue

            for name in (attacker, victim, assister):
                if name and name not in stats:
                    stats[name] = _make_stats()
                    kast_rounds[name] = set()

            if victim: stats[victim]["deaths"] += 1
            if attacker and attacker != victim:
                stats[attacker]["kills"] += 1
                if is_hs: stats[attacker]["hs"] += 1
                if r_num not in first_kill_tracker:
                    first_kill_tracker.add(r_num)
                    stats[attacker]["fk"] += 1
                kast_rounds[attacker].add(r_num)
            if assister and assister != attacker and assister != victim:
                stats[assister]["assists"] += 1
                kast_rounds[assister].add(r_num)

    if not df_hurts.empty:
        for _, row in df_hurts.iterrows():
            attacker = safe_str(row.get("attacker_name"))
            dmg_h = safe_int(row.get("dmg_health"))
            if attacker and dmg_h > 0:
                if attacker not in stats:
                    stats[attacker] = _make_stats()
                stats[attacker]["dmg"] += dmg_h

    player_stats_records = []
    for player, s in stats.items():
        if not player or player not in player_to_team_name:
            continue
        team = player_to_team_name[player]
        adr = s["dmg"] / num_rounds if num_rounds > 0 else 0.0
        kast_pct = (len(kast_rounds.get(player, set())) / num_rounds) * 100.0 if num_rounds > 0 else 0.0
        base_survival = 1.0 - (s["deaths"] / num_rounds) if num_rounds > 0 else 0.0

        player_stats_records.append({
            "match_id": match_id, "name": player, "team": team,
            "kills": s["kills"], "deaths": s["deaths"], "assists": s["assists"],
            "hs": s["hs"], "fk": s["fk"],
            "adr": round(adr, 1),
            "eco_adj_kpts": round(s["eco_kpts"] / max(num_rounds, 1), 3),
            "survival_rating": round(max(0.0, min(1.0, base_survival)), 3),
            "round_swing_impact": round(s["rs_impact"], 3),
            "kast_pct": round(min(100.0, kast_pct), 1),
            "rcs": 0.0
        })
    print(f" {len(player_stats_records)} players")

    # ── Write to DuckDB (atomic transaction) ──
    print(f"  Writing to DuckDB...", end="", flush=True)
    t_db_start = time.time()
    os.makedirs(os.path.dirname(db_path) or ".", exist_ok=True)
    conn = duckdb.connect(db_path)
    init_duckdb_schema(conn)

    df_matches_out = pd.DataFrame([{
        "match_id": match_id, "map_name": map_name,
        "demo_filename": demo_filename, "demo_size_bytes": demo_size,
        "num_rounds": num_rounds,
        "t_score": running_t_score, "ct_score": running_ct_score,
        "parsed_at": pd.Timestamp.now()
    }])
    df_rounds_out = pd.DataFrame(rounds_records)
    df_events_out = pd.DataFrame(events_records)
    df_stats_out = pd.DataFrame(player_stats_records)

    # Atomic: delete old data then insert new inside a transaction
    conn.execute("BEGIN TRANSACTION")
    try:
        for table in ["matches", "rounds", "ticks", "events", "player_match_stats"]:
            conn.execute(f"DELETE FROM {table} WHERE match_id = ?", [match_id])

        conn.execute("""
            INSERT INTO matches (match_id, map_name, demo_filename, demo_size_bytes,
                                 num_rounds, t_score, ct_score, parsed_at)
            SELECT match_id, map_name, demo_filename, demo_size_bytes,
                   num_rounds, t_score, ct_score, parsed_at
            FROM df_matches_out
        """)
        if not df_rounds_out.empty:
            conn.execute("INSERT INTO rounds SELECT * FROM df_rounds_out")
        if not df_ticks_out.empty:
            conn.execute("INSERT INTO ticks SELECT * FROM df_ticks_out")
        if not df_events_out.empty:
            conn.execute("INSERT INTO events SELECT * FROM df_events_out")
        if not df_stats_out.empty:
            conn.execute("INSERT INTO player_match_stats SELECT * FROM df_stats_out")

        conn.execute("COMMIT")
    except Exception as e:
        conn.execute("ROLLBACK")
        conn.close()
        print(f"\n  [!] DB write failed, rolled back: {e}")
        raise

    conn.close()
    elapsed = time.time() - t_start
    tick_count = len(df_ticks_out)
    db_size_mb = os.path.getsize(db_path) / (1024 * 1024)
    print(f" done in {time.time() - t_db_start:.1f}s")
    print(f"  ✓ {tick_count:,} ticks @ 64Hz | {len(events_records):,} events | {elapsed:.1f}s total | DB: {db_size_mb:.1f} MB")

    # ── Duel Analyzer (best-effort, non-fatal) ──
    if not skip_analytics:
        try:
            from duel_analyzer import DuelAnalyzer
            analyzer = DuelAnalyzer(match_id)
            analyzer.process_match(df_hurts, df_ticks_raw, df_fires, df_deaths, df_bombs)
            output_dir = os.path.dirname(dem_path) or "."
            analyzer.export_to_csv(
                os.path.join(output_dir, f"{match_id}_events.csv"),
                os.path.join(output_dir, f"{match_id}_baselines.csv")
            )
        except Exception as e:
            print(f"  [!] DuelAnalyzer: {e}")


# ── CLI ──────────────────────────────────────────────────────────────────

def print_db_summary(db_path):
    """Print a summary of what's currently in the database."""
    if not os.path.exists(db_path):
        print(f"[DB] No database found at {db_path}")
        return
    conn = duckdb.connect(db_path, read_only=True)
    try:
        matches = conn.execute("SELECT match_id, map_name, num_rounds, t_score, ct_score FROM matches ORDER BY parsed_at").fetchall()
        total_ticks = conn.execute("SELECT count(*) FROM ticks").fetchone()[0]
        total_events = conn.execute("SELECT count(*) FROM events").fetchone()[0]
        db_size = os.path.getsize(db_path) / (1024 * 1024)

        print(f"\n{'─' * 70}")
        print(f"  Database: {db_path} ({db_size:.1f} MB)")
        print(f"  {len(matches)} matches | {total_ticks:,} ticks | {total_events:,} events")
        print(f"{'─' * 70}")
        print(f"  {'Match ID':<45} {'Map':<15} {'Rounds':>6} {'Score':>7}")
        print(f"  {'─'*45} {'─'*15} {'─'*6} {'─'*7}")
        for mid, mmap, nrounds, t_sc, ct_sc in matches:
            print(f"  {mid:<45} {mmap:<15} {nrounds:>6} {t_sc:>3}-{ct_sc:<3}")
        print(f"{'─' * 70}\n")
    finally:
        conn.close()


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description="Extract CS2 demo data into a DuckDB database.")
    parser.add_argument("input_path", help="Path to a .dem file or a directory containing .dem files")
    parser.add_argument("db_destination", nargs="?", default=DEFAULT_DB_PATH, help="Destination DuckDB file path")
    parser.add_argument("--force", action="store_true", help="Re-extract even if the demo is already in the database")
    parser.add_argument("--skip-analytics", action="store_true", help="Skip running the DuelAnalyzer after extraction")
    
    args = parser.parse_args()

    input_path = args.input_path
    db_destination = args.db_destination
    force = args.force
    skip_analytics = args.skip_analytics

    if os.path.isdir(input_path):
        dem_files = sorted([os.path.join(input_path, f) for f in os.listdir(input_path) if f.endswith(".dem")])
        print(f"[*] Found {len(dem_files)} demo files in '{input_path}'")
        for i, dem_file in enumerate(dem_files, 1):
            print(f"\n[{i}/{len(dem_files)}] ─────────────────────────────────────────")
            try:
                extract_demo_to_duckdb(dem_file, db_destination, force=force, skip_analytics=skip_analytics)
            except Exception as e:
                print(f"  [!] FAILED: {e}")
                import traceback
                traceback.print_exc()
    else:
        extract_demo_to_duckdb(input_path, db_destination, force=force, skip_analytics=skip_analytics)

    print_db_summary(db_destination)
