#include "TeamWidget.h"
#include <algorithm>

TeamWidget::TeamWidget(QWidget *parent) : QWidget(parent) {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(4); // Tight spacing between players

    // 1. Initialize the Team Header
    m_teamInfoWidget = new TeamInfoWidget(this);
    m_mainLayout->addWidget(m_teamInfoWidget);

    // 2. Initialize the 5 Player Rows
    for (int i = 0; i < 5; ++i) {
        PlayerInfoWidget *playerWidget = new PlayerInfoWidget(this);
        m_playerWidgets.append(playerWidget);
        m_mainLayout->addWidget(playerWidget);

        // In Qt, to catch hover events on a child widget without modifying the child class
        // heavily, you can install an EventFilter, OR simply ensure PlayerInfoWidget 
        // emits hover signals which we connect here.
        // Assuming PlayerInfoWidget emits these:
        connect(playerWidget, &PlayerInfoWidget::hoverStarted, this, [this, playerWidget]() {
            emit playerHoverStarted(playerWidget->currentSteamID());
        });
        
        connect(playerWidget, &PlayerInfoWidget::hoverEnded, this, [this, playerWidget]() {
            emit playerHoverEnded(playerWidget->currentSteamID());
        });
    }
    
    // Push everything to the top if the widget is stretched
    m_mainLayout->addStretch();
}

void TeamWidget::updateData(
    const RoundMetadata* metadata,
    const QVector<PlayerFrameData>& currentPlayers,
    Side side,
    bool minimal,
    std::optional<int> hoveredPlayerSteamID,
    std::optional<double> winPrediction,
    bool winPredictionLoading,
    bool winPredictionSuccess) 
{
    // 1. Update the Header
    m_teamInfoWidget->updateData(metadata, side, minimal, winPrediction, winPredictionLoading, winPredictionSuccess);
    m_teamInfoWidget->setVisible(!minimal);

    // 2. Sort the players alphabetically by name (Replicating your React sort)
    QVector<PlayerFrameData> sortedPlayers = currentPlayers;
    std::sort(sortedPlayers.begin(), sortedPlayers.end(), [](const PlayerFrameData& a, const PlayerFrameData& b) {
        return QString::fromStdString(a.name).compare(QString::fromStdString(b.name), Qt::CaseInsensitive) < 0;
    });

    // 3. Update the 5 Player Widgets
    for (int i = 0; i < 5; ++i) {
        if (i < sortedPlayers.size()) {
            const PlayerFrameData& pData = sortedPlayers[i];
            
            bool isHovered = hoveredPlayerSteamID.has_value() && (hoveredPlayerSteamID.value() == pData.steamID);
            
            m_playerWidgets[i]->updateData(pData, side, minimal, isHovered);
            m_playerWidgets[i]->setVisible(true);
        } else {
            // Hide unused slots (e.g., if a player disconnected and there are only 4)
            m_playerWidgets[i]->setVisible(false);
        }
    }
}