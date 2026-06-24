#ifndef PROJECTILELISTWIDGET_H
#define PROJECTILELISTWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QMap>
#include <QSet>
#include <QString>

// Assuming these structs are defined in your types header
struct ThrowerInfo {
    int steamID;
    QString name;
    QString side;
};

struct ProjectileInfo {
    int uniqueID;
    QString matchId;
    QString mapName;
    int roundNum;
    int startTick;
    QString teamKey;
    QString opponentKey;
    QString projectileType;
    ThrowerInfo thrower;
};

class ProjectileListWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProjectileListWidget(QWidget *parent = nullptr);
    ~ProjectileListWidget() = default;

    // Equivalent to your React props
    void updateData(const QMap<int, ProjectileInfo>& selectedProjectiles, int totalRoundCount, const QString& csVersion);

signals:
    // Replacing the React callback props
    void projectileRemoved(int key);
    void projectileHovered(int key);
    void projectileHoverCleared();
    void projectileClicked(int key, const QString& roundId, int throwerSteamId);
    void replayAllRequested(); // Handled by the parent manager

private slots:
    void onCellClicked(int row, int column);
    void onCellEntered(int row, int column);

protected:
    // To handle clearing the hover state when the mouse leaves the table entirely
    void leaveEvent(QEvent *event) override;

private:
    QTableWidget *m_table;
    QLabel *m_summaryLabel;
    QPushButton *m_replayButton;
    
    QMap<int, ProjectileInfo> m_currentData;

    void setupTable();
    QString formatTime(int tick, const QString& csVersion);
};

#endif // PROJECTILELISTWIDGET_H