#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QDirIterator>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent), m_initialized(false)
{
}

DatabaseManager::~DatabaseManager() {
    close();
}

DatabaseManager& DatabaseManager::instance() {
    static DatabaseManager inst;
    return inst;
}

bool DatabaseManager::initialize(const QString &dbPath) {
    if (m_initialized) return true;

    // Ensure containing directory exists
    QFileInfo dbFileInfo(dbPath);
    QDir().mkpath(dbFileInfo.absolutePath());

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        qDebug() << "Failed to open SQLite database at" << dbPath << ":" << m_db.lastError().text();
        return false;
    }

    // Enable WAL mode for parallel read/write performance
    QSqlQuery walQuery(m_db);
    if (!walQuery.exec("PRAGMA journal_mode=WAL;")) {
        qDebug() << "Warning: Failed to set SQLite WAL mode:" << walQuery.lastError().text();
    }

    // Enable foreign keys
    QSqlQuery fkQuery(m_db);
    if (!fkQuery.exec("PRAGMA foreign_keys=ON;")) {
        qDebug() << "Warning: Failed to enable SQLite foreign keys:" << fkQuery.lastError().text();
    }

    createTables();
    m_initialized = true;
    qDebug() << "SQLite Database initialized successfully at" << dbPath;
    return true;
}

void DatabaseManager::close() {
    if (m_db.isOpen()) {
        m_db.close();
    }
    m_initialized = false;
}

void DatabaseManager::createTables() {
    QSqlQuery query(m_db);

    // Create Matches table
    QString createMatchesSql = 
        "CREATE TABLE IF NOT EXISTS matches ("
        "  match_id TEXT PRIMARY KEY,"
        "  map_name TEXT,"
        "  team_a TEXT,"
        "  team_b TEXT,"
        "  team_a_score INTEGER,"
        "  team_b_score INTEGER,"
        "  winner TEXT,"
        "  coach_a TEXT,"
        "  coach_b TEXT,"
        "  igl_a TEXT,"
        "  igl_b TEXT,"
        "  team_a_players TEXT,"
        "  team_b_players TEXT,"
        "  file_path TEXT"
        ");";

    if (!query.exec(createMatchesSql)) {
        qDebug() << "Failed to create matches table:" << query.lastError().text();
    }

    // Create Rounds table
    QString createRoundsSql =
        "CREATE TABLE IF NOT EXISTS rounds ("
        "  round_id TEXT PRIMARY KEY,"
        "  match_id TEXT,"
        "  round_num INTEGER,"
        "  map_name TEXT,"
        "  t_team TEXT,"
        "  ct_team TEXT,"
        "  t_score INTEGER,"
        "  ct_score INTEGER,"
        "  winning_side TEXT,"
        "  winning_team TEXT,"
        "  round_end_reason TEXT,"
        "  is_pistol INTEGER,"
        "  FOREIGN KEY(match_id) REFERENCES matches(match_id) ON DELETE CASCADE"
        ");";

    if (!query.exec(createRoundsSql)) {
        qDebug() << "Failed to create rounds table:" << query.lastError().text();
    }

    // Create Player Match Stats table
    QString createStatsSql =
        "CREATE TABLE IF NOT EXISTS player_match_stats ("
        "  stat_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  match_id TEXT,"
        "  player_name TEXT,"
        "  team TEXT,"
        "  kills INTEGER,"
        "  deaths INTEGER,"
        "  assists INTEGER,"
        "  hs INTEGER,"
        "  fk INTEGER,"
        "  adr REAL,"
        "  eco_adj_kpts REAL DEFAULT 0,"
        "  survival_rating REAL DEFAULT 0,"
        "  round_swing_impact REAL DEFAULT 0,"
        "  kast_pct REAL DEFAULT 0,"
        "  rcs REAL DEFAULT 0,"
        "  xrws REAL DEFAULT 0,"
        "  FOREIGN KEY(match_id) REFERENCES matches(match_id) ON DELETE CASCADE"
        ");";

    if (!query.exec(createStatsSql)) {
        qDebug() << "Failed to create player_match_stats table:" << query.lastError().text();
    }
}

bool DatabaseManager::addMatch(const QString &matchId, const QString &mapName, 
                             const QString &teamA, const QString &teamB, 
                             int scoreA, int scoreB, const QString &winner,
                             const QString &coachA, const QString &coachB,
                             const QString &iglA, const QString &iglB,
                             const QString &playersA, const QString &playersB,
                             const QString &filePath) 
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO matches "
        "(match_id, map_name, team_a, team_b, team_a_score, team_b_score, winner, "
        " coach_a, coach_b, igl_a, igl_b, team_a_players, team_b_players, file_path) "
        "VALUES (:match_id, :map_name, :team_a, :team_b, :team_a_score, :team_b_score, :winner, "
        " :coach_a, :coach_b, :igl_a, :igl_b, :team_a_players, :team_b_players, :file_path)"
    );

    query.bindValue(":match_id", matchId);
    query.bindValue(":map_name", mapName);
    query.bindValue(":team_a", teamA);
    query.bindValue(":team_b", teamB);
    query.bindValue(":team_a_score", scoreA);
    query.bindValue(":team_b_score", scoreB);
    query.bindValue(":winner", winner);
    query.bindValue(":coach_a", coachA);
    query.bindValue(":coach_b", coachB);
    query.bindValue(":igl_a", iglA);
    query.bindValue(":igl_b", iglB);
    query.bindValue(":team_a_players", playersA);
    query.bindValue(":team_b_players", playersB);
    query.bindValue(":file_path", filePath);

    if (!query.exec()) {
        qDebug() << "Failed to insert match:" << query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::addRound(const QString &roundId, const QString &matchId, 
                             int roundNum, const QString &mapName,
                             const QString &tTeam, const QString &ctTeam, 
                             int tScore, int ctScore, const QString &winningSide, 
                             const QString &winningTeam, const QString &endReason, 
                             bool isPistol) 
{
    if (!m_db.isOpen()) return false;

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO rounds "
        "(round_id, match_id, round_num, map_name, t_team, ct_team, t_score, ct_score, "
        " winning_side, winning_team, round_end_reason, is_pistol) "
        "VALUES (:round_id, :match_id, :round_num, :map_name, :t_team, :ct_team, :t_score, :ct_score, "
        " :winning_side, :winning_team, :round_end_reason, :is_pistol)"
    );

    query.bindValue(":round_id", roundId);
    query.bindValue(":match_id", matchId);
    query.bindValue(":round_num", roundNum);
    query.bindValue(":map_name", mapName);
    query.bindValue(":t_team", tTeam);
    query.bindValue(":ct_team", ctTeam);
    query.bindValue(":t_score", tScore);
    query.bindValue(":ct_score", ctScore);
    query.bindValue(":winning_side", winningSide);
    query.bindValue(":winning_team", winningTeam);
    query.bindValue(":round_end_reason", endReason);
    query.bindValue(":is_pistol", isPistol ? 1 : 0);

    if (!query.exec()) {
        qDebug() << "Failed to insert round:" << query.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::addMatchStat(const QString &matchId, const QString &playerName, const QString &team,
                                   int kills, int deaths, int assists, int hs, int fk, double adr,
                                   double ecoAdjKpts, double survivalRating, double roundSwingImpact, 
                                   double kastPct, double rcs, double xrws) {
    if (!m_initialized) return false;

    QSqlQuery query(m_db);
    query.prepare("INSERT INTO player_match_stats "
                  "(match_id, player_name, team, kills, deaths, assists, hs, fk, adr, "
                  "eco_adj_kpts, survival_rating, round_swing_impact, kast_pct, rcs, xrws) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(matchId);
    query.addBindValue(playerName);
    query.addBindValue(team);
    query.addBindValue(kills);
    query.addBindValue(deaths);
    query.addBindValue(assists);
    query.addBindValue(hs);
    query.addBindValue(fk);
    query.addBindValue(adr);
    query.addBindValue(ecoAdjKpts);
    query.addBindValue(survivalRating);
    query.addBindValue(roundSwingImpact);
    query.addBindValue(kastPct);
    query.addBindValue(rcs);
    query.addBindValue(xrws);

    if (!query.exec()) {
        qWarning() << "Failed to add match stat:" << query.lastError().text();
        return false;
    }
    return true;
}

#include <QProcess>
#include <QCoreApplication>

void DatabaseManager::runExtractionAndScan(const QString &demosDir, const QString &outputDir, std::function<void(QString)> progressCallback) {
    if (progressCallback) progressCallback("Scanning demos directory for unextracted files...");
    
    QProcess process;
    process.setProgram("python3");
    QStringList args;
    args << "/home/useryay/Projects/scrap/src_code/src/qt_app/extract_demo.py" 
         << demosDir 
         << outputDir;
    process.setArguments(args);
    
    // We want this to block so we don't start the UI without DB, 
    // but we can pump events so UI doesn't freeze completely if called from UI thread
    process.start();
    if (!process.waitForStarted()) {
        if (progressCallback) progressCallback("Failed to start extraction process.");
        return;
    }
    
    while (process.state() == QProcess::Running || process.state() == QProcess::Starting) {
        if (process.waitForReadyRead(100)) {
            QString out = process.readAllStandardOutput();
            if (progressCallback && !out.trimmed().isEmpty()) {
                // Split by line and grab last valid line
                QStringList lines = out.split('\n', Qt::SkipEmptyParts);
                if (!lines.isEmpty()) {
                    progressCallback(lines.last().trimmed());
                }
            }
        }
        QCoreApplication::processEvents();
    }
    
    // Ensure we capture any remaining output and the process finishes gracefully
    process.waitForFinished();
    
    if (progressCallback) progressCallback("Extraction complete. Updating database...");
    
    // Now scan
    scanExtractedData();
    
    if (progressCallback) progressCallback("Database update complete.");
}

void DatabaseManager::scanExtractedData() {
    QDir extractedDir("/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data");
    
    // Find all round_1.json files in subdirectories
    QDirIterator it(extractedDir.absolutePath(), QStringList() << "round_1.json", QDir::Files, QDirIterator::Subdirectories);
    
    if (!it.hasNext()) {
        qWarning() << "No extracted round_1.json data found in" << extractedDir.absolutePath();
        return;
    }

    // Clear existing DB to prevent stale data
    m_db.transaction();
    QSqlQuery clearQuery(m_db);
    clearQuery.exec("DELETE FROM player_match_stats");
    clearQuery.exec("DELETE FROM rounds");
    clearQuery.exec("DELETE FROM matches");

    while (it.hasNext()) {
        QString firstRoundPath = it.next();
        QFileInfo firstRoundInfo(firstRoundPath);
        QDir matchDir = firstRoundInfo.dir();
        QString folderName = matchDir.dirName(); // This is like 'the-mongolz-vs-lynn-vision-ancient'
        
        // Skip loose round files in the root extracted_match_data directory
        // (these are stale artifacts from single-file extraction runs)
        if (folderName == extractedDir.dirName()) {
            qDebug() << "Skipping loose round_1.json in root directory:" << firstRoundPath;
            continue;
        }
        
        QFile firstRoundFile(firstRoundPath);
        if (!firstRoundFile.open(QIODevice::ReadOnly)) continue;
        
        QByteArray data = firstRoundFile.readAll();
        firstRoundFile.close();
        
        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonObject root = doc.object();
        
        QString mapName = root["mapName"].toString();
        QString tTeam = root["tTeam"].toString();
        QString ctTeam = root["ctTeam"].toString();
        
        QString safeFolder = folderName;
        QString matchId = "extracted_" + safeFolder.replace("-", "_");
        
        // Scan all rounds first to compute final scores
        QFileInfoList fileList = matchDir.entryInfoList(QStringList() << "round_*.json", QDir::Files, QDir::Name);
        
        int finalTeamAScore = 0;
        int finalTeamBScore = 0;
        
        // Collect all round data
        struct RoundInfo {
            int roundNum;
            QString winningSide;
            QString winningTeam;
            QString endReason;
            int tScore;
            int ctScore;
        };
        QVector<RoundInfo> rounds;
        
        for (const QFileInfo& fileInfo : fileList) {
            QFile roundFile(fileInfo.absoluteFilePath());
            if (!roundFile.open(QIODevice::ReadOnly)) continue;
            
            QJsonDocument rDoc = QJsonDocument::fromJson(roundFile.readAll());
            QJsonObject rObj = rDoc.object();
            roundFile.close();
            
            RoundInfo ri;
            ri.roundNum = rObj["roundNum"].toInt();
            ri.winningSide = rObj["winningSide"].toString();
            ri.winningTeam = rObj["winningTeam"].toString();
            ri.endReason = rObj["roundEndReason"].toString();
            ri.tScore = rObj["tScore"].toInt();
            ri.ctScore = rObj["ctScore"].toInt();
            
            // Track score: tTeam is team_a, ctTeam is team_b
            if (ri.winningTeam == tTeam) {
                finalTeamAScore++;
            } else {
                finalTeamBScore++;
            }
            
            rounds.append(ri);
        }
        
        // Determine overall winner
        QString winner = (finalTeamAScore > finalTeamBScore) ? tTeam : ctTeam;
        
        // Add Match to DB with correct final scores
        addMatch(
            matchId, mapName, tTeam, ctTeam, finalTeamAScore, finalTeamBScore, winner, 
            "", "", "", "", "", "", 
            folderName + ".dem"
        );
        
        // Insert all rounds
        for (const RoundInfo& ri : rounds) {
            QString roundId = matchId + QString("_%1").arg(ri.roundNum);
            
            addRound(
                roundId, matchId, ri.roundNum, mapName,
                tTeam, ctTeam, ri.tScore, ri.ctScore,
                ri.winningSide, ri.winningTeam, ri.endReason,
                (ri.roundNum == 1 || ri.roundNum == 13) // Pistol rounds
            );
        }

        // Parse and insert player stats
        QString statsFilePath = matchDir.absoluteFilePath("match_stats.json");
        QFile statsFile(statsFilePath);
        if (statsFile.open(QIODevice::ReadOnly)) {
            QJsonDocument statsDoc = QJsonDocument::fromJson(statsFile.readAll());
            QJsonArray playersArray = statsDoc.object()["players"].toArray();
            for (const QJsonValue& val : playersArray) {
                QJsonObject pObj = val.toObject();
                addMatchStat(matchId, pObj["name"].toString(), pObj["team"].toString(),
                             pObj["kills"].toInt(), pObj["deaths"].toInt(), pObj["assists"].toInt(),
                             pObj["hs"].toInt(), pObj["fk"].toInt(), pObj["adr"].toDouble(),
                             pObj["eco_adj_kpts"].toDouble(0.0), pObj["survival_rating"].toDouble(0.0),
                             pObj["round_swing_impact"].toDouble(0.0), pObj["kast_pct"].toDouble(0.0),
                             pObj["rcs"].toDouble(0.0), pObj["xrws"].toDouble(0.0));
            }
            statsFile.close();
        }
        
        qDebug() << "Successfully scanned" << rounds.size() << "rounds and stats for" << folderName 
                 << "| Score:" << tTeam << finalTeamAScore << "-" << finalTeamBScore << ctTeam;
    }
    
    m_db.commit();
}
