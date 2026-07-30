import os
import time
import datetime

# Optional/External packages with graceful import handling
try:
    import duckdb
except ImportError:
    duckdb = None

try:
    import rarfile
except ImportError:
    rarfile = None

try:
    import requests
except ImportError:
    requests = None

try:
    from bs4 import BeautifulSoup
except ImportError:
    BeautifulSoup = None

try:
    from seleniumbase import SB
except ImportError:
    SB = None

# Import existing extract_demo logic without modifying extract_demo.py
try:
    from extract_demo import extract_demo_to_duckdb, DEFAULT_DB_PATH
except ImportError:
    DEFAULT_DB_PATH = "tmp_folder/cs2_analytics.duckdb"
    extract_demo_to_duckdb = None


def check_dependencies(check_downloader=True):
    """Verify that required packages for downloading & extraction are installed."""
    missing = []
    if duckdb is None:
        missing.append("duckdb")
    if check_downloader:
        if rarfile is None:
            missing.append("rarfile")
        if requests is None:
            missing.append("requests")
        if BeautifulSoup is None:
            missing.append("beautifulsoup4")
        if SB is None:
            missing.append("seleniumbase")

    if missing:
        print(f"\n[!] Missing required Python package(s): {', '.join(missing)}")
        print(f"    Please install or run with your virtual environment:")
        print(f"    ./venv/bin/python3 download_demos.py ...")
        print(f"    Or install: pip install {' '.join(missing)}\n")
        return False
    return True


def update_match_metadata(db_path, match_id, match_date, tournament_name):
    """
    Ensure match_date and tournament_name columns exist in DuckDB matches table,
    and update the record for match_id.
    """
    if duckdb is None or not os.path.exists(db_path):
        return
    conn = duckdb.connect(db_path)
    try:
        # Check/Add match_date column if missing
        try:
            conn.execute("SELECT match_date FROM matches LIMIT 0")
        except Exception:
            conn.execute("ALTER TABLE matches ADD COLUMN match_date VARCHAR DEFAULT ''")

        # Check/Add tournament_name column if missing
        try:
            conn.execute("SELECT tournament_name FROM matches LIMIT 0")
        except Exception:
            conn.execute("ALTER TABLE matches ADD COLUMN tournament_name VARCHAR DEFAULT ''")

        conn.execute("""
            UPDATE matches 
            SET match_date = ?, tournament_name = ?
            WHERE match_id = ?
        """, [match_date or '', tournament_name or '', match_id])
    except Exception as e:
        print(f"  [!] Failed to update match metadata: {e}")
    finally:
        conn.close()


def clean_tournament_name_from_archive(archive_name):
    """Fallback utility to clean archive filename into a readable tournament/match string."""
    name = os.path.splitext(os.path.basename(archive_name))[0]
    name = name.replace("_", " ").replace("-", " ")
    return name.title()


def download_file_with_progress(session, download_url, target_dir):
    """Downloads a file using requests with live speed and size tracking."""
    import re
    print("Initiating direct HTTP stream...")
    
    response = session.get(download_url, stream=True)
    
    # If HLTV serves the intermediate HTML waiting page instead of the binary file
    content_type = response.headers.get('Content-Type', '').lower()
    if 'text/html' in content_type:
        print("Hit HLTV waiting page. Extracting final file link...")
        soup = BeautifulSoup(response.text, 'html.parser')
        
        real_url = None
        # Strategy 1: Look for meta refresh tag
        meta_refresh = soup.find('meta', attrs={'http-equiv': lambda x: x and x.lower() == 'refresh'})
        if meta_refresh:
            content = meta_refresh.get('content', '')
            if 'url=' in content.lower():
                real_url = content.split('url=')[-1].strip("'\" ")

        # Strategy 2: Look for direct download fallback link or data attribute
        if not real_url:
            fallback = (
                soup.find('a', attrs={'data-manuel-download': True}) or 
                soup.find('a', href=lambda h: h and ('/download/demo/' in h or '.rar' in h)) or
                soup.find('a', class_=lambda c: c and 'download' in c.lower())
            )
            if fallback:
                real_url = fallback.get('href')

        # Strategy 3: Regex match in full HTML text for /download/demo/ link or .rar link
        if not real_url:
            match = re.search(r'href=["\'](/download/demo/\d+[^"\'\s]*)["\']', response.text)
            if match:
                real_url = match.group(1)

        if real_url:
            if real_url.startswith('/'):
                real_url = f"https://www.hltv.org{real_url}"
            print(f"Redirecting to final file URL: {real_url}")
            response = session.get(real_url, stream=True)
        else:
            print("Failed to find direct file URL from waiting page.")
            return None, ""

    # Get file name from headers
    content_disp = response.headers.get('content-disposition', '')
    if 'filename=' in content_disp:
        archive_name = content_disp.split('filename=')[1].strip('"\'')
    else:
        archive_name = "demo_archive.rar"

    file_path = os.path.join(target_dir, archive_name)
    total_size = int(response.headers.get('content-length', 0))

    start_time = time.time()
    last_time = time.time()
    downloaded_bytes = 0
    last_bytes = 0

    print(f"Downloading archive: {archive_name}")

    with open(file_path, 'wb') as f:
        for chunk in response.iter_content(chunk_size=65536):
            if chunk:
                f.write(chunk)
                downloaded_bytes += len(chunk)

                now = time.time()
                time_delta = now - last_time

                if time_delta >= 0.5: # Update UI twice a second
                    speed_mbps = ((downloaded_bytes - last_bytes) / (1024 * 1024)) / time_delta
                    downloaded_mb = downloaded_bytes / (1024 * 1024)
                    
                    if total_size > 0:
                        total_mb = total_size / (1024 * 1024)
                        percent = (downloaded_bytes / total_size) * 100
                        print(f"\rProgress: {downloaded_mb:.1f}/{total_mb:.1f} MB ({percent:.1f}%) | Speed: {speed_mbps:.2f} MB/s   ", end="", flush=True)
                    else:
                        print(f"\rDownloaded: {downloaded_mb:.1f} MB | Speed: {speed_mbps:.2f} MB/s   ", end="", flush=True)

                    last_bytes = downloaded_bytes
                    last_time = now

    print(f"\nDownload complete: {archive_name}")
    return file_path, archive_name


def download_and_process_demo(
    url, 
    target_dir="demos", 
    convert_to_duckdb=True, 
    delete_dem_after=True, 
    db_path=DEFAULT_DB_PATH,
    force=False,
    skip_analytics=False
):
    """
    Downloads an HLTV demo archive, extracts .dem files, extracts date & tournament name,
    optionally converts .dem to DuckDB, and deletes original .dem files post-conversion.
    """
    if not check_dependencies(check_downloader=True):
        return None

    target_dir = os.path.abspath(target_dir)
    os.makedirs(target_dir, exist_ok=True)

    demo_url = None
    cookies_dict = {}
    user_agent = ""
    tournament_name = ""

    print(f"Connecting to: {url}")

    # --- STEP 1: USE SELENIUM ONLY TO PASS CLOUDFLARE & GET COOKIES & TOURNAMENT NAME ---
    with SB(uc=True, headless=True) as sb:
        sb.uc_open_with_reconnect(url, 4)

        # Scrape tournament/event name if available on HLTV match page
        try:
            if sb.is_element_visible('.event'):
                tournament_name = sb.get_text('.event').strip()
            elif sb.is_element_visible('.event-name'):
                tournament_name = sb.get_text('.event-name').strip()
        except Exception:
            tournament_name = ""

        if "/matches/" in url:
            print("Match page loaded. Extracting demo download link...")
            try:
                sb.wait_for_element('a[data-demo-link]', timeout=15)
                demo_element = sb.find_element('a[data-demo-link]')
                demo_path = demo_element.get_attribute('data-demo-link') or demo_element.get_attribute('href')

                if demo_path.startswith('/'):
                    demo_url = f"https://www.hltv.org{demo_path}"
                else:
                    demo_url = demo_path
            except Exception as e:
                print(f"Error locating demo link: {e}")
                return None
        else:
            demo_url = url

        print("Cloudflare bypassed. Extracting authentication tokens...")
        raw_cookies = sb.driver.get_cookies()
        cookies_dict = {c['name']: c['value'] for c in raw_cookies}
        user_agent = sb.execute_script("return navigator.userAgent;")

    # --- STEP 2: INSTANT DOWNLOAD VIA FAST HTTP REQUESTS ---
    session = requests.Session()
    session.headers.update({
        "User-Agent": user_agent,
        "Referer": url
    })
    session.cookies.update(cookies_dict)

    archive_path, archive_name = download_file_with_progress(session, demo_url, target_dir)

    if not archive_path or not os.path.exists(archive_path):
        print("Download failed.")
        return None

    if not tournament_name:
        tournament_name = clean_tournament_name_from_archive(archive_name)

    print(f"Tournament Name: '{tournament_name}'")

    # --- STEP 3: EXTRACT .dem FILES ---
    print(f"Extracting .dem files to {target_dir}...")
    extracted_dem_files = []
    try:
        with rarfile.RarFile(archive_path) as rf:
            for member in rf.infolist():
                if member.filename.endswith(".dem"):
                    rf.extract(member, path=target_dir)
                    extracted_dem_files.append(os.path.join(target_dir, member.filename))
        print(f"Extraction successful: Found {len(extracted_dem_files)} .dem file(s).")
    except Exception as e:
        print(f"Extraction error (ensure 'unrar' binary is installed): {e}")
        return None

    # Delete original RAR archive file
    try:
        os.remove(archive_path)
        print("Deleted archive .rar file to conserve storage.")
    except Exception as e:
        print(f"Cleanup error for archive: {e}")

    # --- STEP 4: CONVERSION TO DUCKDB & CLEANUP OF .dem FILES ---
    for dem_path in extracted_dem_files:
        if not os.path.exists(dem_path):
            continue

        # Extract file modification date as match_date (date played)
        mtime = os.path.getmtime(dem_path)
        match_date = datetime.datetime.fromtimestamp(mtime).strftime("%Y-%m-%d")
        match_id = os.path.splitext(os.path.basename(dem_path))[0]

        print(f"\nProcessing demo: {os.path.basename(dem_path)}")
        print(f"  Match Date : {match_date}")
        print(f"  Tournament : {tournament_name}")

        if convert_to_duckdb:
            if extract_demo_to_duckdb is not None:
                print(f"  Extracting data to DuckDB ({db_path})...")
                max_retries = 3
                success = False
                for attempt in range(1, max_retries + 1):
                    try:
                        extract_demo_to_duckdb(dem_path, db_path=db_path, force=force, skip_analytics=skip_analytics)
                        update_match_metadata(db_path, match_id, match_date, tournament_name)
                        success = True
                        break
                    except Exception as e:
                        err_msg = str(e)
                        if "lock" in err_msg.lower() or "conflicting lock" in err_msg.lower():
                            if attempt < max_retries:
                                print(f"  [!] Database locked by another process. Retrying ({attempt}/{max_retries}) in 3s...")
                                time.sleep(3)
                            else:
                                print(f"  [!] Could not write to DuckDB (Database file locked by another process).")
                        else:
                            print(f"  [!] DuckDB conversion error for {dem_path}: {e}")
                            break

                if success:
                    print(f"  ✓ DuckDB extraction & metadata update successful.")
                    if delete_dem_after:
                        os.remove(dem_path)
                        print(f"  ✓ Deleted original demo file to save disk space: {os.path.basename(dem_path)}")
                else:
                    print(f"  [!] Saved .dem file in '{os.path.basename(target_dir)}/{os.path.basename(dem_path)}' so you can re-extract later.")
            else:
                print("  [!] extract_demo module not available for conversion.")

    print("\nProcess finished successfully!")


def edit_existing_db(db_path=DEFAULT_DB_PATH, only_empty=True):
    """
    Interactive CLI tool to review and edit match date and tournament name
    for records currently in the DuckDB database.
    By default (only_empty=True), only shows matches where date or tournament is missing/empty.
    """
    if duckdb is None:
        print("[!] duckdb python package is required to edit the database.")
        print("    Please install it: pip install duckdb")
        return

    if not os.path.exists(db_path):
        print(f"[!] Database file not found at: {db_path}")
        return

    conn = duckdb.connect(db_path)
    try:
        # Ensure match_date and tournament_name columns exist
        try:
            conn.execute("SELECT match_date FROM matches LIMIT 0")
        except Exception:
            conn.execute("ALTER TABLE matches ADD COLUMN match_date VARCHAR DEFAULT ''")

        try:
            conn.execute("SELECT tournament_name FROM matches LIMIT 0")
        except Exception:
            conn.execute("ALTER TABLE matches ADD COLUMN tournament_name VARCHAR DEFAULT ''")

        if only_empty:
            matches = conn.execute("""
                SELECT match_id, map_name, num_rounds, t_score, ct_score, match_date, tournament_name 
                FROM matches 
                WHERE match_date IS NULL OR match_date = '' OR tournament_name IS NULL OR tournament_name = ''
                ORDER BY parsed_at
            """).fetchall()
        else:
            matches = conn.execute("""
                SELECT match_id, map_name, num_rounds, t_score, ct_score, match_date, tournament_name 
                FROM matches 
                ORDER BY parsed_at
            """).fetchall()

        if not matches:
            if only_empty:
                print("✓ All matches in the database already have Date and Tournament Name set!")
                print("  (Use '--edit-all' if you wish to re-edit filled records).")
            else:
                print("[!] No matches found in database.")
            return

        mode_str = "Missing/Empty Metadata Records Only" if only_empty else "All Database Records"
        print(f"\n=======================================================")
        print(f"   DuckDB Match Record Editor ({len(matches)} matches)")
        print(f"   Mode: {mode_str}")
        print(f"=======================================================")
        print("Instructions:")
        print(" - Press [Enter] to keep current value")
        print(" - Type new value and press [Enter] to update")
        print(" - Type 's' to skip to next match")
        print(" - Type 'q' to quit editing session\n")

        for idx, (mid, mmap, nrounds, t_sc, ct_sc, cur_date, cur_tourn) in enumerate(matches, 1):
            cur_date_str = cur_date if cur_date else "Not Set"
            cur_tourn_str = cur_tourn if cur_tourn else "Not Set"

            print(f"-------------------------------------------------------")
            print(f"Match [{idx}/{len(matches)}]: {mid}")
            print(f"Map         : {mmap} | Rounds: {nrounds} ({t_sc}-{ct_sc})")
            print(f"Current Date: {cur_date_str}")
            print(f"Tournament  : {cur_tourn_str}")
            print(f"-------------------------------------------------------")

            action = input("Press [Enter] to edit, 's' to skip, 'q' to quit: ").strip().lower()
            if action == 'q':
                print("Exiting editor.")
                break
            elif action == 's':
                print("Skipped.")
                continue

            new_date = input(f"New Date (YYYY-MM-DD) [{cur_date_str}]: ").strip()
            new_tourn = input(f"New Tournament Name [{cur_tourn_str}]: ").strip()

            updated_date = new_date if new_date else (cur_date or "")
            updated_tourn = new_tourn if new_tourn else (cur_tourn or "")

            conn.execute("""
                UPDATE matches 
                SET match_date = ?, tournament_name = ? 
                WHERE match_id = ?
            """, [updated_date, updated_tourn, mid])
            print(f"✓ Match '{mid}' updated successfully!\n")

    finally:
        conn.close()


def main():
    import argparse
    parser = argparse.ArgumentParser(description="HLTV Demo Downloader & DuckDB Converter")
    parser.add_argument("--links", default="links.txt", help="File containing HLTV match URLs (default: links.txt)")
    parser.add_argument("--db", default=DEFAULT_DB_PATH, help="Path to DuckDB database")
    parser.add_argument("--no-convert", action="store_true", help="Download only, do not extract to DuckDB")
    parser.add_argument("--keep-dem", action="store_true", help="Keep .dem files after DuckDB conversion (do not delete)")
    parser.add_argument("--force", action="store_true", help="Re-extract even if the demo is already in the database")
    parser.add_argument("--skip-analytics", action="store_true", help="Skip running the DuelAnalyzer after extraction")
    parser.add_argument("--edit-db", action="store_true", help="Launch interactive DuckDB record editor for missing/empty records")
    parser.add_argument("--edit-all", action="store_true", help="Launch interactive DuckDB record editor for ALL records")

    args = parser.parse_args()

    if args.edit_db or args.edit_all:
        edit_existing_db(args.db, only_empty=not args.edit_all)
        return

    # Check if links file exists
    links_file = args.links
    if not os.path.exists(links_file):
        print(f"\nFile '{links_file}' not found.")
        print("Choose an option:")
        print("1. Create links.txt and paste URLs")
        print("2. Run Interactive DuckDB Editor")
        print("3. Exit")
        choice = input("Option (1/2/3): ").strip()
        if choice == "2":
            edit_existing_db(args.db)
        return

    with open(links_file, "r") as file:
        urls = [url.strip() for url in file.readlines() if url.strip()]

    if not urls:
        print(f"No URLs found in '{links_file}'.")
        return

    convert = not args.no_convert
    delete_dem = not args.keep_dem

    print(f"\n=======================================================")
    print(f" Starting Batch Processing: {len(urls)} match link(s)")
    print(f" Convert to DuckDB : {convert}")
    print(f" Delete .dem after : {delete_dem}")
    print(f" Force Re-extract  : {args.force}")
    print(f" Skip Analytics    : {args.skip_analytics}")
    print(f" Database Path     : {args.db}")
    print(f"=======================================================\n")

    for i, link in enumerate(urls, 1):
        print(f"--- Processing Match {i} of {len(urls)} ---")
        download_and_process_demo(
            link, 
            convert_to_duckdb=convert, 
            delete_dem_after=delete_dem, 
            db_path=args.db,
            force=args.force,
            skip_analytics=args.skip_analytics
        )

    print("\nAll downloads and conversions in queue completed!")


if __name__ == "__main__":
    main()
