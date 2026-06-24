#include "TeamInfoWidget.h"
#include <QVariant>
#include <QCursor>
#include <cmath>

TeamInfoWidget::TeamInfoWidget(QWidget *parent) : QWidget(parent) {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);
    
    setStyleSheet("TeamInfoWidget { background-color: #15151a; border: 1px solid #2d2d37; border-radius: 6px; }");

    m_teamIconLabel = new QLabel(this);
    m_teamIconLabel->setFixedSize(20, 20); // Replaces TeamIcon size={20}
    
    m_teamNameLabel = new QLabel(this);
    m_teamNameLabel->setStyleSheet("color: white; font-weight: bold;");
    m_teamNameLabel->setCursor(Qt::PointingHandCursor); // Make it look clickable

    connect(m_teamNameLabel, &QLabel::linkActivated, this, [this](){
        emit teamLinkActivated(m_currentTeamKey, m_currentMapName);
    });

    m_winPredictionBadge = new QPushButton(this);
    m_winPredictionBadge->setCursor(Qt::PointingHandCursor);
    m_winPredictionBadge->setToolTip("Expected Win %\n(Click for more info)"); // Replaces OverlayTrigger Tooltip
    connect(m_winPredictionBadge, &QPushButton::clicked, this, &TeamInfoWidget::showWinPredictionInfo);

    m_loadingSpinner = new QLabel("↻", this);
    m_loadingSpinner->setStyleSheet("color: #666; font-weight: bold;");
    m_loadingSpinner->setVisible(false);

    m_scoreLabel = new QLabel(this);
    m_scoreLabel->setStyleSheet("color: white; font-size: 18px; font-weight: bold; font-family: 'Inter', sans-serif;");
    m_scoreLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    mainLayout->addWidget(m_teamIconLabel);
    mainLayout->addWidget(m_teamNameLabel);
    mainLayout->addWidget(m_loadingSpinner);
    mainLayout->addWidget(m_winPredictionBadge);
    mainLayout->addStretch(); // Pushes the score to the right
    mainLayout->addWidget(m_scoreLabel);
}

void TeamInfoWidget::updateData(
    const RoundMetadata* metadata, 
    Side side, 
    bool minimal, 
    std::optional<double> winPrediction, 
    bool winPredictionLoading, 
    bool winPredictionSuccess) 
{
    if (minimal) {
        setVisible(false);
        return;
    }
    
    setVisible(true);

    if (metadata) {
        m_currentTeamKey = (side == Side::CT) ? metadata->ct_team_key : metadata->t_team_key;
        m_currentMapName = metadata->mapname;
        
        QString teamName = (side == Side::CT) ? metadata->ct_team : metadata->t_team;
        int teamScore = (side == Side::CT) ? metadata->ct_score : metadata->t_score;

        m_teamNameLabel->setText(QString("<a href='#'>%1</a>").arg(teamName.toUpper()));
        m_scoreLabel->setText(QString::number(teamScore));

        m_teamIconLabel->setPixmap(QPixmap(QString(":/icons/teams/%1.png").arg(m_currentTeamKey)).scaled(20, 20));

        updateWinPrediction(winPrediction, winPredictionLoading, winPredictionSuccess);
    } else {
        m_teamNameLabel->setText("Loading...");
        m_scoreLabel->clear();
        m_winPredictionBadge->setVisible(false);
    }
}

void TeamInfoWidget::updateWinPrediction(std::optional<double> winPrediction, bool loading, bool success) {
    if (!success) {
        m_winPredictionBadge->setVisible(false);
        m_loadingSpinner->setVisible(false);
        return;
    }

    if (loading) {
        m_winPredictionBadge->setVisible(false);
        m_loadingSpinner->setVisible(true);
        return;
    }

    m_loadingSpinner->setVisible(false);

    if (winPrediction.has_value()) {
        double probability = winPrediction.value() * 100.0;
        int displayPercentage = calculateDisplayPercentage(probability);
        QColor bgColor = calculateWinColor(probability);

        QString style = QString(
            "QPushButton { "
            "  background-color: %1; "
            "  border: none; "
            "  border-radius: 4px; "
            "  font-size: 12px; "
            "  font-weight: bold; "
            "  color: white; "
            "  padding: 4px 6px; "
            "}"
        ).arg(bgColor.name());

        m_winPredictionBadge->setStyleSheet(style);
        m_winPredictionBadge->setText(QString("%1%").arg(displayPercentage));
        m_winPredictionBadge->setVisible(true);
    } else {
        m_winPredictionBadge->setVisible(false);
    }
}

int TeamInfoWidget::calculateDisplayPercentage(double probability) {
    if (probability == 0.0) return 0;
    if (probability < 1.0) return 1;
    if (probability > 99.0 && probability < 100.0) return 99;
    if (probability == 100.0) return 100;
    return qRound(probability);
}

QColor TeamInfoWidget::calculateWinColor(double probability) {
    
    int hue = qRound((probability * 120.0) / 100.0);
    
    int saturation = qRound(0.70 * 255.0); // 70%
    int lightness = qRound(0.20 * 255.0);  // 20%
    
    return QColor::fromHsl(hue, saturation, lightness);
}