#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QSqlDatabase>
#include <QString>
#include <QObject>

class DatabaseManager : public QObject {
    Q_OBJECT

public:
    static DatabaseManager& instance();

    bool initialize(const QString &dbPath);
    void close();
    void scanExtractedData();

    bool isInitialized() const { return m_initialized; }
    QSqlDatabase database() const { return m_db; }

    bool addMatch(const QString &matchId, const QString &mapName, 
                  const QString &teamA, const QString &teamB, 
                  int scoreA, int scoreB, const QString &winner,
                  const QString &coachA, const QString &coachB,
                  const QString &iglA, const QString &iglB,
                  const QString &playersA, const QString &playersB,
                  const QString &filePath);

    bool addRound(const QString &roundId, const QString &matchId, 
                  int roundNum, const QString &mapName,
                  const QString &tTeam, const QString &ctTeam, 
                  int tScore, int ctScore, const QString &winningSide, 
                  const QString &winningTeam, const QString &endReason, 
                  bool isPistol);

    bool addMatchStat(const QString &matchId, const QString &playerName, const QString &team,
                      int kills, int deaths, int assists, int hs, int fk, double adr,
                      double ecoAdjKpts = 0.0, double survivalRating = 0.0, 
                      double roundSwingImpact = 0.0, double kastPct = 0.0, 
                      double rcs = 0.0, double xrws = 0.0);

    void runExtractionAndScan(const QString &demosDir, const QString &outputDir, std::function<void(QString)> progressCallback = nullptr);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    void createTables();
    QJsonObject readJsonHeader(const QString &filePath);

    QSqlDatabase m_db;
    bool m_initialized;
};

#endif // DATABASEMANAGER_H
