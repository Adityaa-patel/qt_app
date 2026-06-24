#ifndef ANALYSEINSPECTORWIDGET_H
#define ANALYSEINSPECTORWIDGET_H

#include <QWidget>
#include <QProgressBar>
#include <QSlider>
#include <QLabel>
#include <QPushButton>
#include <QButtonGroup>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMap>
#include <QStringList>

// Assuming Player structure from previous steps
struct Player {
    QString name;
    QString teamKey;
    int steamId;
};

class AnalyseInspectorWidget : public QWidget {
    Q_OBJECT

public:
    explicit AnalyseInspectorWidget(QWidget *parent = nullptr);
    ~AnalyseInspectorWidget() = default;

    // Methods to update the UI from the Manager
    void setProgress(double progress, int currentRounds, int totalRounds);
    void setAvailablePlayers(const QMap<int, Player>& players, const QMap<int, QColor>& playerColors);
    void setFilteredRoundCount(int count);

signals:
    // Emitted when the user changes filters. The Manager connects to these.
    void analysisTypeChanged(const QString& type);
    void targetTeamChanged(bool isOpponent);
    void sideChanged(const QStringList& sides);
    void economyChanged(const QStringList& economyTypes);
    void versusTypeChanged(const QStringList& versusTypes);
    void bombsiteChanged(const QStringList& bombsites);
    void activePlayersChanged(const QList<int>& steamIds);
    void heatmapSmoothingChanged(double value);
    
    void matchesButtonClicked();

private:
    QVBoxLayout *m_mainLayout;
    
    QProgressBar *m_progressBar;
    QLabel *m_progressLabel;
    
    QLabel *m_roundCountLabel;
    QPushButton *m_matchesButton;

    // Helper to create the equivalent of React's "MultiSelectButtonGroup"
    QWidget* createSegmentedControl(const QMap<QString, QString>& options, QButtonGroup* outGroup, bool multiSelect = false);
    
    // UI Groups
    QButtonGroup *m_analysisTypeGroup;
    QButtonGroup *m_targetTeamGroup;
    QButtonGroup *m_sideGroup;
    QButtonGroup *m_economyGroup;
    
    // Heatmap specific
    QWidget *m_heatmapControlsWidget;
    QSlider *m_heatmapSlider;

    void onAnalysisTypeToggled(int id, bool checked);
};

#endif // ANALYSEINSPECTORWIDGET_H