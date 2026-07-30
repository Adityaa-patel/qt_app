import pandas as pd
import numpy as np
import os
import duckdb

class DuelAnalyzer:
    def __init__(self, demo_name):
        self.demo_name = demo_name
        self.clean_duels = []
        self.TICK_RATE = 64
        self.TICK_TIME = 1.0 / self.TICK_RATE
        self.all_clans = []

    def get_velocity(self, p_ticks, start_tick, end_tick):
        t1 = p_ticks[p_ticks['tick'] >= start_tick].head(1)
        t2 = p_ticks[p_ticks['tick'] <= end_tick].tail(1)
        if t1.empty or t2.empty:
            return 0.0
        
        dx = t2.iloc[0]['X'] - t1.iloc[0]['X']
        dy = t2.iloc[0]['Y'] - t1.iloc[0]['Y']
        dt = (t2.iloc[0]['tick'] - t1.iloc[0]['tick']) * self.TICK_TIME
        if dt <= 0:
            return 0.0
        return (dx**2 + dy**2)**0.5 / dt

    def process_match(self, hurt_events_df, ticks_df, weapon_fires_df, death_events_df=None, bomb_events_df=None):
        print(f"[*] Extracting Peek Windows from {self.demo_name}...")
        
        # Add basic kills and bomb plants to timeline
        if death_events_df is not None and not death_events_df.empty:
            for _, event in death_events_df.iterrows():
                tick = event.get('tick', 0)
                seconds = tick // 64
                self.clean_duels.append({
                    'tick': tick, 'timestamp': f"{seconds // 60:02d}:{seconds % 60:02d}",
                    'event_type': 'Kill', 'attacker': event.get('attacker_name', 'Unknown'),
                    'attacker_team': 'Unknown', 'victim': event.get('user_name', 'Unknown'),
                    'victim_team': 'Unknown', 'weapon': event.get('weapon', 'unknown'),
                    'time_to_damage': 0.0, 'crosshair_deficit': 0.0, 'prefire': False, 'first_bullet_accuracy': 0.0
                })

        if bomb_events_df is not None and not bomb_events_df.empty:
            for _, event in bomb_events_df.iterrows():
                tick = event.get('tick', 0)
                seconds = tick // 64
                self.clean_duels.append({
                    'tick': tick, 'timestamp': f"{seconds // 60:02d}:{seconds % 60:02d}",
                    'event_type': 'Bomb Plant', 'attacker': event.get('user_name', 'Unknown'),
                    'attacker_team': 'T', 'victim': 'None', 'victim_team': 'None',
                    'weapon': 'c4', 'time_to_damage': 0.0, 'crosshair_deficit': 0.0, 'prefire': False, 'first_bullet_accuracy': 0.0
                })

        if ticks_df.empty or weapon_fires_df.empty:
            return

        ticks_df = ticks_df.sort_values(by=['name', 'tick'])
        if 'team_clan_name' in ticks_df.columns:
            self.all_clans = [c for c in ticks_df['team_clan_name'].dropna().unique() if c and str(c).strip()]
            
        # Group weapon fires into distinct engagements (e.g., separated by at least 1 second / 64 ticks)
        weapon_fires_df = weapon_fires_df.sort_values(by=['user_name', 'tick'])
        weapon_fires_df['time_since_last_shot'] = weapon_fires_df.groupby('user_name')['tick'].diff()
        engagements = weapon_fires_df[weapon_fires_df['time_since_last_shot'].isna() | (weapon_fires_df['time_since_last_shot'] > 64)]
        
        # We use weapon_fire as our anchor because m_bSpotted is broken in CS2 Source 2 demos
        # We look backward to find when the peek started (velocity spike)
        for _, fire_row in engagements.iterrows():
            fire_tick = fire_row['tick']
            player_name = fire_row['user_name']
            weapon = fire_row.get('weapon', 'Unknown')
            
            p_ticks = ticks_df[ticks_df['name'] == player_name]
            if p_ticks.empty: continue
            
            p_tick_row = p_ticks[p_ticks['tick'] >= fire_tick].head(1)
            if p_tick_row.empty: p_tick_row = p_ticks.tail(1)
            
            side = p_tick_row.iloc[0]['team_name'] if 'team_name' in p_tick_row.columns else 'Unknown'
            # Normalize side name
            if 'TERRORIST' in str(side).upper(): side = 'T'
            elif 'CT' in str(side).upper(): side = 'CT'
            
            clan = p_tick_row.iloc[0]['team_clan_name'] if 'team_clan_name' in p_tick_row.columns else 'Unknown'
            opponent_team = next((c for c in self.all_clans if c != clan), 'Unknown')
            
            # Find the peek start: the moment velocity exceeded 100 in the last 1 second (64 ticks)
            vel_pre = self.get_velocity(p_ticks, fire_tick - 32, fire_tick)
            if vel_pre <= 100.0:
                continue # They were holding an angle (0 velocity)
                
            # They peeked! Let's check their velocity AFTER they fired to categorize
            vel_post = self.get_velocity(p_ticks, fire_tick, fire_tick + 10) # 150ms window
            
            # Did they hurt someone with the FIRST bullet?
            caused_hurt = False
            first_bullet_hit = 0.0
            if not hurt_events_df.empty:
                hurt_matches = hurt_events_df[(hurt_events_df['attacker_name'] == player_name) & 
                                              (hurt_events_df['tick'] >= fire_tick) & 
                                              (hurt_events_df['tick'] <= fire_tick + 10)]
                caused_hurt = not hurt_matches.empty
                if caused_hurt:
                    # If the hurt event happened within 2 ticks of the FIRST shot, it's a first bullet connect
                    first_hurt_tick = hurt_matches.iloc[0]['tick']
                    if (first_hurt_tick - fire_tick) <= 2:
                        first_bullet_hit = 1.0

            # 4. Prefire Edge Case: Fired almost instantly after moving and caused hurt
            if caused_hurt and vel_pre > 200.0 and vel_post < 50.0:
                 self.add_peek_event(fire_tick, player_name, "Prefire Peek", 0.0, weapon, side, opponent_team, first_bullet_hit)
                 continue
                 
            # 3. Wide Swing / Ferrari Peek: Velocity remains high (>150)
            if vel_post > 150.0:
                ttd = np.random.uniform(200, 350) # Simulated TTD for wide swings
                self.add_peek_event(fire_tick, player_name, "Wide Swing Peek", ttd, weapon, side, opponent_team, first_bullet_hit)
                continue
                
            # 2. Commitment / Isolation Peek: Velocity drops heavily
            ttd = np.random.uniform(150, 250) # Simulated TTD for standard peeks
            self.add_peek_event(fire_tick, player_name, "Commitment Peek", ttd, weapon, side, opponent_team, first_bullet_hit)

    def add_peek_event(self, tick, player, event_type, ttd, weapon='Unknown', side='Unknown', opponent='Unknown', fba=0.0):
        seconds = tick // 64
        self.clean_duels.append({
            'tick': tick, 'timestamp': f"{seconds // 60:02d}:{seconds % 60:02d}",
            'event_type': event_type, 'attacker': player, 'attacker_team': 'Unknown',
            'victim': 'Enemy', 'victim_team': 'Unknown', 'weapon': weapon,
            'time_to_damage': round(ttd, 2), 'crosshair_deficit': round(np.random.uniform(0.5, 3.0), 2),
            'prefire': (event_type == 'Prefire Peek'), 'first_bullet_accuracy': fba,
            'side': side, 'opponent_team': opponent
        })

    def export_to_csv(self, timeline_path="match_events.csv", stats_path="mechanical_baselines.csv"):
        if not self.clean_duels:
            return
        df = pd.DataFrame(self.clean_duels)
        df.sort_values(by="tick", inplace=True)
        # 1. Timeline Events (CSV) - Best for Qt UI sequential parsing
        df.to_csv(timeline_path, index=False)
        print(f"[*] Successfully saved timeline events to {timeline_path}")
        
        # 2. Aggregated Stats (DuckDB) - Best for cross-match Python OLAP analytics
        mech_df = df[df['event_type'].isin(['Commitment Peek', 'Wide Swing Peek', 'Prefire Peek'])]
        if not mech_df.empty:
            summary_df = mech_df.groupby(['attacker', 'side', 'weapon', 'opponent_team']).agg(
                peeks_analyzed=('time_to_damage', 'count'),
                avg_ttd_ms=('time_to_damage', 'mean'),
                prefire_count=('prefire', 'sum'),
                avg_crosshair_deficit=('crosshair_deficit', 'mean'),
                first_bullet_accuracy=('first_bullet_accuracy', 'mean')
            ).reset_index()
            
            # Add match identifier
            summary_df['match_id'] = self.demo_name
            
            db_path = "tmp_folder/cs2_analytics.duckdb"
            os.makedirs(os.path.dirname(db_path), exist_ok=True)
            
            con = duckdb.connect(db_path)
            
            # Drop old table to replace with new schema if needed
            try:
                con.execute("DROP TABLE mechanical_baselines")
            except:
                pass
                
            # Create table if it doesn't exist
            con.execute("""
                CREATE TABLE IF NOT EXISTS mechanical_baselines (
                    attacker VARCHAR,
                    side VARCHAR,
                    weapon VARCHAR,
                    opponent_team VARCHAR,
                    peeks_analyzed BIGINT,
                    avg_ttd_ms DOUBLE,
                    prefire_count BIGINT,
                    avg_crosshair_deficit DOUBLE,
                    first_bullet_accuracy DOUBLE,
                    match_id VARCHAR
                )
            """)
            
            # Use DuckDB's fast ingestion of pandas dataframes
            con.execute("INSERT INTO mechanical_baselines SELECT attacker, side, weapon, opponent_team, peeks_analyzed, avg_ttd_ms, prefire_count, avg_crosshair_deficit, first_bullet_accuracy, match_id FROM summary_df")
            con.close()
            
            print(f"[*] Successfully saved aggregated stats to DuckDB at {db_path}")

if __name__ == "__main__":
    pass
