#include "TeamIconWidget.h"
#include <QPainter>
#include <QFile>
#include <QStringList>
#include <cmath>

// Dark color palette translated from your JS array
const QStringList COLOR_PALETTE = {
    "#1A252F", "#5D2A6B", "#1B5E20", "#B71C1C",
    "#E65100", "#0D47A1", "#4A148C", "#004D40",
    "#BF360C", "#212121", "#00695C", "#BF360C",
    "#1565C0", "#424242", "#8D1B1B", "#5D4037"
};

TeamIconWidget::TeamIconWidget(QWidget *parent) 
    : QWidget(parent), m_iconSize(20), m_opacity(1.0), m_hasLogo(false) {}

void TeamIconWidget::setTeamData(const QString& name, const QString& flag, int size, double opacity) {
    m_name = name;
    m_flag = flag;
    m_iconSize = size;
    m_opacity = opacity;

    setFixedSize(m_iconSize, m_iconSize);

    // Replicating your team_logos check. 
    // We check if the file exists in the compiled Qt Resources.
    QString resourcePath = QString(":/logos/%1.png").arg(name.toLower());
    
    if (QFile::exists(resourcePath)) {
        m_logoPixmap = QPixmap(resourcePath).scaled(
            m_iconSize, m_iconSize, 
            Qt::KeepAspectRatio, 
            Qt::SmoothTransformation
        );
        m_hasLogo = true;
    } else {
        m_hasLogo = false;
    }

    // Trigger a repaint with the new data
    update();
}

int TeamIconWidget::hashString(const QString& str) const {
    int hash = 0;
    for (int i = 0; i < str.length(); ++i) {
        // unicode() returns the character code, equivalent to charCodeAt()
        hash = ((hash << 5) - hash) + str.at(i).unicode();
    }
    return std::abs(hash);
}

QColor TeamIconWidget::getTeamColor(const QString& teamName) const {
    int colorIndex = hashString(teamName) % COLOR_PALETTE.size();
    return QColor(COLOR_PALETTE[colorIndex]);
}

void TeamIconWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setOpacity(m_opacity);

    QRect rect(0, 0, m_iconSize, m_iconSize);

    if (m_hasLogo) {
        // Draw the cached team logo
        painter.drawPixmap(rect, m_logoPixmap);
    } 
    else if (!m_flag.isEmpty()) {
        // Draw the flag emoji (Modern OS text rendering handles emojis perfectly)
        QFont flagFont = painter.font();
        flagFont.setPixelSize(m_iconSize);
        painter.setFont(flagFont);
        painter.drawText(rect, Qt::AlignCenter, m_flag);
    } 
    else {
        // Procedurally draw the fallback bordered circle
        QColor bgColor = getTeamColor(m_name);
        
        // Emulating: border: `2px solid #ddd`
        QPen borderPen(QColor("#dddddd"), 2);
        painter.setPen(borderPen);
        painter.setBrush(bgColor);
        
        // Draw the circle slightly inside the rect to account for border width
        QRectF circleRect(1, 1, m_iconSize - 2, m_iconSize - 2);
        painter.drawEllipse(circleRect);

        // Draw the first character of the team name
        QString firstChar = m_name.left(1).toUpper();
        
        painter.setPen(QColor("#eeeeee")); // Text color
        QFont textFont = painter.font();
        textFont.setBold(true);
        // Emulating: Math.max(circleSize * 0.4, 8)
        textFont.setPixelSize(std::max(static_cast<int>(m_iconSize * 0.4), 8)); 
        painter.setFont(textFont);
        
        painter.drawText(rect, Qt::AlignCenter, firstChar);
    }
}