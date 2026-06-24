#include "TeamWidget.h"
#include <algorithm>

TeamWidget::TeamWidget(QWidget *parent) : QWidget(parent) {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(4); // Tight spacing between players

    m_teamInfoWidget = new TeamInfoWidget(this);
    m_mainLayout->addWidget(m_teamInfoWidget);

    for (int i = 0; i < 5; ++i) {
        PlayerInfoWidget *playerWidget = new PlayerInfoWidget(this);
        m_playerWidgets.append(playerWidget);
        m_mainLayout->addWidget(playerWidget);

        connect(playerWidget, &PlayerInfoWidget::hoverStarted, this, [this, playerWidget]() {
            emit playerHoverStarted(playerWidget->currentSteamID());
        });
        
        connect(playerWidget, &PlayerInfoWidget::hoverEnded, this, [this, playerWidget]() {
            emit playerHoverEnded(playerWidget->currentSteamID());
        });
    }
    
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
    m_teamInfoWidget->updateData(metadata, side, minimal, winPrediction, winPredictionLoading, winPredictionSuccess);
    m_teamInfoWidget->setVisible(!minimal);

    QVector<PlayerFrameData> sortedPlayers = currentPlayers;
    std::sort(sortedPlayers.begin(), sortedPlayers.end(), [](const PlayerFrameData& a, const PlayerFrameData& b) {
        return QString::fromStdString(a.name).compare(QString::fromStdString(b.name), Qt::CaseInsensitive) < 0;
    });

    for (int i = 0; i < 5; ++i) {
        if (i < sortedPlayers.size()) {
            const PlayerFrameData& pData = sortedPlayers[i];
            
            bool isHovered = hoveredPlayerSteamID.has_value() && (hoveredPlayerSteamID.value() == pData.steamID);
            
            m_playerWidgets[i]->updateData(pData, side, minimal, isHovered);
            m_playerWidgets[i]->setVisible(true);
        } else {
            m_playerWidgets[i]->setVisible(false);
        }
    }
}