#!/usr/bin/env python3
"""
analytics_engine.py - CS2Demoo Advanced Sabermetrics & ML Pipeline
Build V1.0 - Predictive Win Share and Markov-Chain Probability Engines
"""

import json
import os
import math
import numpy as np
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import roc_auc_score, brier_score_loss

# ── Module 1: Economy-Adjusted Event Engine ──────────────────────────────

# Comprehensive weapon cost mapping covering all CS2 demo weapon names
WEAPON_COSTS = {
    # Tier 1: Snipers
    "awp": 4750, "g3sg1": 5000, "scar20": 5000,
    # Tier 2: Premium Rifles
    "ak47": 2700, "m4a1": 3100, "m4a1_silencer": 2900,
    "m4a1_silencer_off": 2900, "aug": 3300, "sg556": 3000,
    # Tier 3: Secondary Rifles
    "galilar": 1800, "famas": 2050,
    # Tier 4: SMGs / Heavies
    "mac10": 1050, "mp9": 1250, "ump45": 1200, "p90": 2350,
    "mp7": 1500, "mp5sd": 1500, "bizon": 1400,
    "xm1014": 2000, "mag7": 1300, "nova": 1050,
    "sawedoff": 1100, "negev": 1700, "m249": 5200,
    # Tier 5: Upgraded Pistols
    "deagle": 700, "revolver": 700, "tec9": 500,
    "fiveseven": 500, "cz75a": 500, "p250": 300,
    "elite": 300,
    # Tier 6: Starter Pistols / Knife
    "glock": 200, "hkp2000": 200, "usp_silencer": 200,
    "knife": 0, "knife_t": 0, "bayonet": 0,
    "c4": 0, "taser": 200,
    # Grenades (minimal cost, treat as tier 6 for weapon-based classification)
    "hegrenade": 0, "flashbang": 0, "smokegrenade": 0,
    "molotov": 0, "incgrenade": 0, "decoy": 0,
}


class EconomyEngine:
    @staticmethod
    def classify_weapon_tier(weapon_name):
        """
        Classifies a weapon into Tier 1-6 based on its cost.
        Works directly with demo parser weapon names.
        """
        if not weapon_name or weapon_name == "nan":
            return 6

        weapon = weapon_name.lower().strip()
        cost = WEAPON_COSTS.get(weapon, 0)

        if cost >= 4000:
            return 1  # Sniper
        if cost >= 2700:
            return 2  # Premium Rifle
        if cost >= 1800:
            return 3  # Secondary Rifle
        if cost >= 1000:
            return 4  # SMG/Heavy
        if cost >= 300:
            return 5  # Upgraded Pistol
        return 6  # Starter / Knife / Grenade

    @staticmethod
    def calculate_e_value(primary_weapon, has_armor, has_helmet):
        """
        Calculates E_value and returns Tier (1-6).
        E_value = Cost_Armor + Cost_MostExpensiveWeapon
        """
        weapon = (primary_weapon or "").lower().strip()
        cost = WEAPON_COSTS.get(weapon, 0)

        if has_helmet:
            cost += 1000
        elif has_armor:
            cost += 650

        if cost >= 4000:
            return 1
        if cost >= 2700:
            return 2
        if cost >= 1800:
            return 3
        if cost >= 1000:
            return 4
        if cost >= 300:
            return 5
        return 6

    @staticmethod
    def get_duel_multiplier(attacker_tier, victim_tier, is_attacker_t_side):
        """
        Historical win probability matrix.
        Returns the K_pts adjusted value using formula: K_pts = (1 - P_win) / 0.5
        """
        tier_diff = victim_tier - attacker_tier

        # Base 50-50 duel probability
        p_win = 0.50

        # Adjust based on tier differential (~5% per tier difference)
        p_win += (tier_diff * 0.05)

        # Side bias (CT has slight defensive advantage on rifles)
        if not is_attacker_t_side and attacker_tier <= 3:
            p_win += 0.02
        elif is_attacker_t_side and attacker_tier <= 3:
            p_win -= 0.02

        # Clamp probability
        p_win = max(0.05, min(0.95, p_win))

        # K_pts = (1 - P_win) / 0.5
        k_pts = (1.0 - p_win) / 0.5

        return round(k_pts, 3)

    @staticmethod
    def get_eco_death_penalty(victim_tier, attacker_tier):
        """
        Penalty Trigger: If a Tier 1/2 player is killed by a Tier 5/6 player,
        multiply the negative impact of the death on the Survival Rating by 1.5.
        """
        if victim_tier <= 2 and attacker_tier >= 5:
            return 1.5
        return 1.0


# ── Module 2: Round Swing Calculator ─────────────────────────────────────

class RoundSwingCalculator:
    def __init__(self):
        # (T_alive, CT_alive) -> T win probability
        self.advantage_matrix = {
            (5, 5): 0.48, (5, 4): 0.65, (4, 5): 0.32,
            (5, 3): 0.78, (3, 5): 0.18,
            (5, 2): 0.88, (2, 5): 0.10,
            (5, 1): 0.95, (1, 5): 0.04,
            (4, 4): 0.50, (4, 3): 0.68, (3, 4): 0.30,
            (4, 2): 0.80, (2, 4): 0.16,
            (4, 1): 0.90, (1, 4): 0.08,
            (3, 3): 0.50, (3, 2): 0.72, (2, 3): 0.25,
            (3, 1): 0.85, (1, 3): 0.12,
            (2, 2): 0.50, (2, 1): 0.75, (1, 2): 0.20,
            (1, 1): 0.50,
        }

    def get_base_probability(self, t_alive, ct_alive, bomb_planted=False):
        """Get T-side win probability for a given alive-count state."""
        if t_alive <= 0:
            return 0.0
        if ct_alive <= 0:
            return 1.0

        t_alive = min(t_alive, 5)
        ct_alive = min(ct_alive, 5)

        prob = self.advantage_matrix.get((t_alive, ct_alive))
        if prob is None:
            # Fallback to ratio-based estimate
            prob = t_alive / (t_alive + ct_alive)

        if bomb_planted:
            prob = min(0.95, prob + 0.25)

        return prob

    def calculate_delta_p(self, state_before, state_after):
        """
        Calculates the delta probability for an event (kill/plant).
        state format: {'t_alive': 5, 'ct_alive': 5, 'bomb_planted': False}
        Returns ΔP = P_after - P_before
        """
        p_before = self.get_base_probability(**state_before)
        p_after = self.get_base_probability(**state_after)
        return p_after - p_before


# ── Module 3 & 4: Sabermetrics ──────────────────────────────────────────

# Maximum ΔP credit per round to prevent blowout distortion (Module 3 cap)
MAX_ROUND_SWING_PER_ROUND = 0.35

# Trade window: 5 seconds * 64 ticks/sec = 320 ticks
TRADE_WINDOW_TICKS = 320

# Credit distribution percentages (Module 2.3)
CREDIT_FINAL_BLOW = 0.60
CREDIT_FLASH_ASSIST = 0.10
CREDIT_TRADE_REBATE = 0.15


class Sabermetrics:
    @staticmethod
    def calculate_rcs(kills_per_round):
        """
        Round Consistency Score: 1 - σ(K_array) / 2.5
        Identifies reliable anchor players vs volatile star players.
        """
        if not kills_per_round or len(kills_per_round) == 0:
            return 0.0
        std_dev = float(np.std(kills_per_round))
        rcs = 1.0 - (std_dev / 2.5)  # Normalized against typical max deviation
        return round(max(0.0, min(1.0, rcs)), 3)

    @staticmethod
    def calculate_hvt_multiplier(victim_match_rating):
        """
        High-Value Target scaling (Module 4.2).
        If victim rating > 1.15 → 1.2x multiplier
        If victim rating < 0.85 → 0.8x multiplier
        Otherwise → 1.0x
        """
        if victim_match_rating > 1.15:
            return 1.2
        if victim_match_rating < 0.85:
            return 0.8
        return 1.0


# ── Module 5: ML Pipeline ───────────────────────────────────────────────

class MLPredictor:
    def __init__(self):
        # Ridge Regression (L2) Logistic Model
        self.model = LogisticRegression(penalty='l2', solver='lbfgs', C=1.0)
        self.is_trained = False

    def train(self, features, labels):
        """
        features: numpy array of [ecoAdjSurvival, KDiff_per_round, kd_ratio, xRWS]
        labels: 1 (Win) or 0 (Loss)
        """
        if len(labels) < 2 or len(set(labels)) < 2:
            print("[ML] Insufficient variance in training data to fit model.")
            return

        self.model.fit(features, labels)
        self.is_trained = True

        predictions = self.model.predict_proba(features)[:, 1]
        roc_auc = roc_auc_score(labels, predictions)
        brier = brier_score_loss(labels, predictions)

        print(f"[ML Pipeline] Trained L2 Model. ROC-AUC: {roc_auc:.3f} | Brier: {brier:.3f}")

    def predict(self, feature_vector):
        if not self.is_trained:
            return 0.5
        return self.model.predict_proba([feature_vector])[0][1]


if __name__ == "__main__":
    print("CS2Demoo Analytics Engine V1.0 initialized.")
    # Test Economy Engine
    print(f"AWP tier: {EconomyEngine.classify_weapon_tier('awp')}")
    print(f"AK-47 tier: {EconomyEngine.classify_weapon_tier('ak47')}")
    print(f"Glock tier: {EconomyEngine.classify_weapon_tier('glock')}")
    print(f"Elite tier: {EconomyEngine.classify_weapon_tier('elite')}")

    k_pts = EconomyEngine.get_duel_multiplier(attacker_tier=3, victim_tier=5, is_attacker_t_side=True)
    print(f"Test Kill (Tier 3 T vs Tier 5 CT): K_pts = {k_pts}")

    # Test Round Swing
    rs = RoundSwingCalculator()
    dp = rs.calculate_delta_p(
        {'t_alive': 5, 'ct_alive': 5, 'bomb_planted': False},
        {'t_alive': 5, 'ct_alive': 4, 'bomb_planted': False}
    )
    print(f"Test Delta P (First Blood by T): {dp:+.3f}")

    # Test RCS
    rcs = Sabermetrics.calculate_rcs([1, 2, 0, 3, 1, 0, 1, 2, 1, 0])
    print(f"Test RCS: {rcs}")
