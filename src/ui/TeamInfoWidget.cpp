#include "TeamInfoWidget.h"
#include <QVariant>
#include <QCursor>
#include <cmath>

TeamInfoWidget::TeamInfoWidget(QWidget *parent) : QWidget(parent) {
    // 1. Setup Main Layout
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 5, 10, 5);
    
    // Base styling (Rounded, Shadow emulation)
    setStyleSheet("TeamInfoWidget { background-color: #15151a; border: 1px solid #2d2d37; border-radius: 6px; }");

    // 2. Team Icon and Name
    m_teamIconLabel = new QLabel(this);
    m_teamIconLabel->setFixedSize(20, 20); // Replaces TeamIcon size={20}
    
    m_teamNameLabel = new QLabel(this);
    m_teamNameLabel->setStyleSheet("color: white; font-weight: bold;");
    m_teamNameLabel->setCursor(Qt::PointingHandCursor); // Make it look clickable

    // Filter link behavior (Replaces your <a> tag)
    connect(m_teamNameLabel, &QLabel::linkActivated, this, [this](){
        emit teamLinkActivated(m_currentTeamKey, m_currentMapName);
    });

    // 3. Win Prediction Badge (Replaces the conditionally rendered <span>)
    m_winPredictionBadge = new QPushButton(this);
    m_winPredictionBadge->setCursor(Qt::PointingHandCursor);
    m_winPredictionBadge->setToolTip("Expected Win %\n(Click for more info)"); // Replaces OverlayTrigger Tooltip
    connect(m_winPredictionBadge, &QPushButton::clicked, this, &TeamInfoWidget::showWinPredictionInfo);

    // 4. Loading State Placeholder
    m_loadingSpinner = new QLabel("↻", this);
    m_loadingSpinner->setStyleSheet("color: #666; font-weight: bold;");
    m_loadingSpinner->setVisible(false);

    // 5. Score Label
    m_scoreLabel = new QLabel(this);
    m_scoreLabel->setStyleSheet("color: white; font-size: 18px; font-weight: bold; font-family: 'Inter', sans-serif;");
    m_scoreLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    // 6. Assemble the layout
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
        // Unpack Metadata
        m_currentTeamKey = (side == Side::CT) ? metadata->ct_team_key : metadata->t_team_key;
        m_currentMapName = metadata->mapname;
        
        QString teamName = (side == Side::CT) ? metadata->ct_team : metadata->t_team;
        int teamScore = (side == Side::CT) ? metadata->ct_score : metadata->t_score;

        // Make team name clickable using HTML subset supported by QLabel
        m_teamNameLabel->setText(QString("<a href='#'>%1</a>").arg(teamName.toUpper()));
        m_scoreLabel->setText(QString::number(teamScore));

        // Load Icon (Assume a resource path based on team key)
        m_teamIconLabel->setPixmap(QPixmap(QString(":/icons/teams/%1.png").arg(m_currentTeamKey)).scaled(20, 20));

        // Handle the Prediction Badge
        updateWinPrediction(winPrediction, winPredictionLoading, winPredictionSuccess);
    } else {
        // Global Loading State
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

        // Apply dynamic QSS (Translating the React inline styles)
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
    // Replicating your specific edge-case rounding logic
    if (probability == 0.0) return 0;
    if (probability < 1.0) return 1;
    if (probability > 99.0 && probability < 100.0) return 99;
    if (probability == 100.0) return 100;
    return qRound(probability);
}

QColor TeamInfoWidget::calculateWinColor(double probability) {
    // React logic: hue = Math.round((probability * 120) / 100)
    // React HSL: hsl(hue, 70%, 20%)
    
    int hue = qRound((probability * 120.0) / 100.0);
    
    // Qt HSL takes Saturation and Lightness as 0-255 instead of percentages
    int saturation = qRound(0.70 * 255.0); // 70%
    int lightness = qRound(0.20 * 255.0);  // 20%
    
    return QColor::fromHsl(hue, saturation, lightness);
}