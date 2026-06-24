#ifndef TEAMINFOWIDGET_H
#define TEAMINFOWIDGET_H
#include "CS2Types.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>
#include <QString>
#include <optional>

// Assuming your types are defined in a shared header
struct RoundMetadata;

class TeamInfoWidget : public QWidget {
    Q_OBJECT

public:
    explicit TeamInfoWidget(QWidget *parent = nullptr);
    ~TeamInfoWidget() = default;

    // Equivalent to your React props
    void updateData(
        const RoundMetadata* metadata, 
        Side side, 
        bool minimal, 
        std::optional<double> winPrediction, 
        bool winPredictionLoading, 
        bool winPredictionSuccess
    );

signals:
    // Replaces the React <a href="..."> and onClick events
    void teamLinkActivated(const QString& teamKey, const QString& mapName);
    void showWinPredictionInfo();

private:
    QLabel *m_teamIconLabel;
    QLabel *m_teamNameLabel;
    QLabel *m_scoreLabel;
    QPushButton *m_winPredictionBadge;
    QLabel *m_loadingSpinner; // Used as a placeholder for a QMovie spinner

    QString m_currentTeamKey;
    QString m_currentMapName;

    void updateWinPrediction(std::optional<double> winPrediction, bool loading, bool success);
    QColor calculateWinColor(double probability);
    int calculateDisplayPercentage(double probability);
};

#endif // TEAMINFOWIDGET_H