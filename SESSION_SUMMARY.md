# CS2Demoo Development Summary

*This document serves as a comprehensive summary of our recent development session, detailing the objectives, applied concepts, successes, failures, and remaining known issues for the CS2Demoo project.*

---

## 🎯 1. What We Are Doing
We are building **CS2Demoo**, a professional-grade Counter-Strike 2 replay viewer and advanced analytics engine. The system is split into two parts:
1. **Python Data Extractor (`extract_demo.py` & `analytics_engine.py`)**: Leverages `demoparser2` to rapidly scan `.dem` files and extract highly granular, frame-by-frame data and event logs.
2. **C++/Qt Frontend Application (`DatabaseManager.cpp`, `MatchStatsWidget.cpp`, etc.)**: A desktop UI that ingests the extracted JSON data into a local SQLite database (`cs2_demoo.db`), rendering interactive timelines, map heatmaps, and advanced sabermetric scoreboards.

Our primary goal during this session was to overhaul the **Economy-Adjusted Event Engine (Module 1)** and **Markov-chain Round Swing calculator (Module 2)**, moving the analytics from a broken, conceptual state to a fully functional, mathematically accurate production state.

---

## 🧠 2. Core Concepts Applied
- **Sabermetrics in Esports**: Moving beyond basic K/D ratios to calculate the true mathematical impact of a player.
- **Eco-Adjusted K-Pts**: Kills are weighted based on the economy tier of the weapon used versus the victim's tier. A pistol kill against a rifle is worth significantly more than a sniper kill against an unarmored opponent.
- **Round Swing ($\Delta P$)**: Using a state-machine (5v5 survivor matrix) to calculate the shift in round-win probability upon every death.
- **Trade Rebates**: Detecting deaths within a strict 5-second window to classify them as "Trades" and appropriately rebate $\Delta P$ credits to the traded teammate.
- **Round Consistency Score (RCS)**: Tracking standard deviations of kill distributions across all rounds to measure reliability.
- **C++/SQLite Interfacing**: Managing schemas and parameterized SQL execution in Qt using `QSqlQuery`.

---

## ✅ 3. What Worked (Successes & Fixes)

1. **Eradicated the Ghost "nan" Player Bug:**
   - *The Problem:* The Python demo parser was returning `NaN` (Not a Number) float values when a kill had no assister. When coerced to a string, this became the literal text `"nan"`, creating a phantom player who amassed hundreds of fake assists, completely corrupting team KAST calculations.
   - *The Fix:* Implemented a strict `safe_name()` sanitization function that filters out `NaN`, `None`, and empty strings.

2. **Fixed Missing Stats for Certain Matches:**
   - *The Problem:* Matches like *The Mongolz vs Lynn Vision* failed to generate a `match_stats.json` file entirely, silently failing due to exceptions thrown by the `"nan"` string bug polluting the First Kill trackers.
   - *The Fix:* The robust sanitization and isolated exception handling now guarantee stat extraction for all demos.

3. **Complete Economy Tier Mapping:**
   - Built a comprehensive `WEAPON_COSTS` dictionary that properly maps internal demo weapon names (like `elite`, `glock`, `ak47`) to their respective economy tiers (1-6).
   - Fully implemented the **Eco Death Penalty**, which actively penalizes the Survival Rating of Tier 1/2 players who are killed by Tier 5/6 (pistol) players.

4. **Accurate KAST Tracking:**
   - Rewrote KAST from a naive, infinitely-scaling counter (which resulted in impossible >100% KASTs) to a strict per-round Boolean set tracking system (Kill OR Assist OR Survived OR Traded).

5. **Resolved the Qt SQLite "Parameter Count Mismatch" Bug:**
   - *The Problem:* C++ was throwing a fatal "Parameter count mismatch" error during database ingestion, despite the SQL schema and bind variables matching perfectly (15 columns).
   - *The Fix:* Discovered a deep quirk/bug in Qt's named-binding parser (`:match_id`) when dealing with large multiline strings. Switched entirely to **positional bindings** (`?` and `addBindValue()`), completely resolving the issue.

6. **Project Rebranding & Git Cleanup:**
   - Purged all instances of the old name ("CS2Lens") across the C++ and Python codebase, rebranding everything to **CS2Demoo**.
   - Scrubbed the repository of unnecessary React frontend files (`cs2demoo_source_code2`), heavy demo files, and compiled test binaries.
   - Wrote a clean `.gitignore` and `README.md`, and initialized a fresh Git repository.

---

## ❌ 4. What Didn't Work (Dead Ends)
- **Named SQLite Bindings in Qt:** We lost time trying to debug the SQL schema and Python extraction for the "Parameter count mismatch" error before realizing the `QSqlQuery` named-binding parser was the actual culprit.
- **Legacy Database Migration:** We initially attempted to use `CREATE TABLE IF NOT EXISTS` to update the SQLite database with new Sabermetrics columns. We learned that SQLite does not retroactively alter existing tables to append missing columns, forcing us to delete the local `.db` file to trigger a fresh schema generation.

---

## 🚧 5. Known Problems & Future TODOs
1. **`xRWS` (Expected Round Win Share) is a Placeholder:**
   - The ML L2-regularized logistic regression model mentioned in the specifications is currently stubbed out. `xRWS` returns `0.0` for all players. This needs actual training logic against map-win outcomes to become functional.
2. **Extraction Performance:**
   - The Python extraction via `demoparser2` operates synchronously round-by-round. While functional, it takes roughly 2-3 minutes to extract a full match. Implementing multithreading/multiprocessing for the round parsing could drastically speed up ingestion times.
3. **Map Heatmap Calibration:**
   - Diagnostic tools (`diagnostic_plot.py`) exist to tune the spatial coordinates of the 2D map renders, but further physical testing of player coordinate mapping against the radar PSD images may be required to ensure perfect accuracy.
