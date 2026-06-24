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
- **Alpha-Channel Pixel Collision**: Using the alpha value of radar PNG pixels (transparent vs opaque) to determine whether a game-world coordinate lands inside the playable map area—no visual recognition or CV libraries needed.
- **Brute-Force Calibration Search**: Sweeping `pos_x`, `pos_y`, and `scale` parameter space to maximize the percentage of player positions that fall on opaque (in-bounds) pixels of the radar image.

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

7. **Contextual UI Binding & Stale Data Fix:**
   - *The Problem:* Selecting a new match from the sidebar did not immediately update the 2D map. It required clicking a specific round, and frequently, stale heatmap data and player positions from a previously viewed match would bleed over onto the wrong map.
   - *The Fix:* Rewired `MainWindow::matchSelected` to immediately query the database for `map_name`, automatically load the correct map image via `updateMap()`, and implemented aggressive `clearHeatmap()` and `clearPlayers()` cleanup functions in `MapGraphicsView`.

8. **Direct-Pixel Heatmap Plotting & Alpha-Channel Boundary Clipping:**
   - *The Problem:* The heatmap was using a blocky, grid-based density blurring algorithm that was barely visible, and plotted points were rendering outside the playable bounds of the map.
   - *The Fix:* Rebuilt `HeatmapGraphicsItem::updateData` to abandon the blur. It now uses `QPainter` to plot raw 1:1 high-visibility 3x3 squares. Crucially, it now checks the alpha channel of the raw radar mask (`m_mapMask`) before drawing; if a translated coordinate lands on a transparent pixel (out-of-bounds), it drops the point entirely, guaranteeing pixel-perfect boundary adherence without heavy computer-vision libraries.

9. **Map Calibration Constants (Auto-Calibrated via `diagnostic_plot.py`):**
   - Built `diagnostic_plot.py`, a Python diagnostic tool that plots ALL player positions from extracted demo data onto radar images. Uses alpha-channel pixel checking to score alignment, then brute-force sweeps `pos_x`/`pos_y`/`scale` to maximize in-bounds percentage.
   - **Calibration Results:**

     | Map | Old Constants | Calibrated Constants | Accuracy |
     |---|---|---|---|
     | `de_dust2` | (already correct) | `pos_x=-2476, pos_y=3239, scale=4.4` | **100%** ✅ |
     | `de_mirage` | (already correct) | `pos_x=-3230, pos_y=1713, scale=5.0` | **99.4%** ✅ |
     | `de_anubis` | `pos_x=-2750, pos_y=3300, scale=5.27` | `pos_x=-2815, pos_y=3330, scale=5.23` | **78.1% → 99.9%** ✅ |
     | `de_ancient` | `pos_x=-2950, pos_y=2120, scale=5.08` | `pos_x=-2940, pos_y=2160, scale=4.98` | **74.5% → 97.5%** ✅ |

   - The calibrated constants were applied to `MapGraphicsView::mapToRadar` in the C++ code.

10. **App Startup Freeze Fix (SQLite Transaction Batching):**
    - *The Problem:* On launch, `DatabaseManager::scanExtractedData` performed hundreds of individual `INSERT` statements without a transaction wrapper, causing a multi-second "Not Responding" hang.
    - *The Fix:* Wrapped the entire scan loop in `m_db.transaction()` / `m_db.commit()`, batching all inserts into a single atomic write. Startup is now near-instant.

11. **App Shutdown Hang Fix (Destructor Cleanup):**
    - *The Problem:* Closing the app would sometimes freeze the entire desktop because background threads (analytics workers, Python extraction subprocess) were not being terminated.
    - *The Fix:* Implemented `MainWindow::~MainWindow()` to explicitly call `QThreadPool::globalInstance()->clear()` and kill the `m_extractionProcess` before the window is destroyed.

12. **Fixed `demoparser2` Event Parsing Bug (List-of-Tuples vs Dict):**
    - *The Problem:* `parser.parse_events(["player_death", ...])` returns a **list of tuples**, not a dictionary. The code was checking `if "player_death" in events:` which silently failed, causing the entire Sabermetrics calculation block to be skipped and `match_stats.json` to be written with all zeros.
    - *The Fix:* Wrapped the call in `dict(parser.parse_events(...))` to convert the tuple-list into a proper dictionary, enabling correct event iteration.

10. **Project Rebranding & Git Cleanup:**
   - Purged all instances of the old name ("CS2Lens") across the C++ and Python codebase, rebranding everything to **CS2Demoo**.
   - Scrubbed the repository of unnecessary React frontend files (`cs2demoo_source_code2`), heavy demo files, and compiled test binaries.
   - Wrote a clean `.gitignore` and `README.md`, and initialized a fresh Git repository.

---

## ❌ 4. What Didn't Work (Dead Ends)
- **Named SQLite Bindings in Qt:** We lost time trying to debug the SQL schema and Python extraction for the "Parameter count mismatch" error before realizing the `QSqlQuery` named-binding parser was the actual culprit.
- **Legacy Database Migration:** We initially attempted to use `CREATE TABLE IF NOT EXISTS` to update the SQLite database with new Sabermetrics columns. We learned that SQLite does not retroactively alter existing tables to append missing columns, forcing us to delete the local `.db` file to trigger a fresh schema generation.
- **Searching for Official Radar Constants Online:** Spent time trying to find the official CS2 `pos_x`/`pos_y`/`scale` values from game files, `awpy`, `demoparser` source, and other GitHub repos. None of these sources had reliable, up-to-date values for all maps. The brute-force auto-calibration approach (`diagnostic_plot.py --calibrate`) turned out to be far more effective.

---

## 🚧 5. Known Problems & Future TODOs
1. **`xRWS` (Expected Round Win Share) is a Placeholder:**
   - The ML L2-regularized logistic regression model mentioned in the specifications is currently stubbed out. `xRWS` returns `0.0` for all players. This needs actual training logic against map-win outcomes to become functional.
2. **Extraction Performance:**
   - The Python extraction via `demoparser2` operates synchronously round-by-round. While functional, it takes roughly 2-3 minutes to extract a full match. Implementing multithreading/multiprocessing for the round parsing could drastically speed up ingestion times.
3. **Map Heatmap Calibration:**
   - Diagnostic tools (`diagnostic_plot.py`) exist to tune the spatial coordinates of the 2D map renders, but further physical testing of player coordinate mapping against the radar PSD images may be required to ensure perfect accuracy.
4. **Deep Spatial Analytics is Useless (Needs Overhaul):**
   - The current "Deep Spatial Analytics" view floods the entire map in uniform yellow for a full-match view. It lacks meaningful filtering (per-player, per-team, per-round, per-side).
   - **Dwell-time intensity is broken:** If a player stays in one spot for a long time, that area should be red (hot), not the same color as areas they merely passed through. Currently there is no spatial clustering—nearby coordinates (player micro-movements) are plotted as independent dots rather than being aggregated into a single hotspot.
   - Pistol rounds show slightly better pathing, but for buy rounds the data is too dense and uniformly colored to be useful.
   - Root cause is partly a single-demo data limitation, but the visualization algorithm itself needs to aggregate nearby points and scale color intensity by dwell time.
5. **Available Matches Sidebar Shows (0)-(0) Score:**
   - The match list in the sidebar currently displays all matches with a `(0) - (0)` score. The final match score (e.g., `13-7`) needs to be extracted from the demo and stored/displayed alongside the match name in the `MatchesFilterWidget`.
