#include "PlayerGraphicsItem.h"
#include <QPainter>
#include <QCursor>
#include <QPropertyAnimation>
#include <QTimer>
#include <cmath>

PlayerGraphicsItem::PlayerGraphicsItem(qint64 steamID, const QString& name, int playerIndex, QGraphicsItem *parent)
    : QGraphicsObject(parent), m_steamID(steamID), m_name(name), m_playerIndex(playerIndex), 
      m_isDimmed(false), m_isActive(false), m_isHovered(false), m_isAlive(true),
      m_hp(100), m_viewX(0), m_takingDamage(false)
{
    setAcceptHoverEvents(true);
    
    m_posAnimation = new QPropertyAnimation(this, "pos", this);
    m_posAnimation->setDuration(250); // Matches the 4FPS 250ms interval perfectly
    m_posAnimation->setEasingCurve(QEasingCurve::Linear);
    
    m_damageFlashTimer = new QTimer(this);
    m_damageFlashTimer->setSingleShot(true);
    connect(m_damageFlashTimer, &QTimer::timeout, this, [this]() {
        m_takingDamage = false;
        update();
    });
    
    m_aimLine = new QGraphicsLineItem(this);
    m_aimLine->setZValue(-1); // Underneath the player circle
    m_aimLine->hide();
}

PlayerGraphicsItem::~PlayerGraphicsItem() {
}

void PlayerGraphicsItem::hoverEnterEvent(QGraphicsSceneHoverEvent *event) {
    if (!m_isDimmed) {
        setCursor(Qt::PointingHandCursor);
        emit playerHoverStarted(m_name, m_playerIndex, m_steamID);
    }
    QGraphicsObject::hoverEnterEvent(event);
}

void PlayerGraphicsItem::hoverLeaveEvent(QGraphicsSceneHoverEvent *event) {
    setCursor(Qt::ArrowCursor);
    emit playerHoverEnded(m_name, m_playerIndex, m_steamID);
    QGraphicsObject::hoverLeaveEvent(event);
}

void PlayerGraphicsItem::mousePressEvent(QGraphicsSceneMouseEvent *event) {
    if (!m_isDimmed) {
        emit playerClicked(m_name, m_playerIndex, m_steamID);
    }
    QGraphicsObject::mousePressEvent(event);
}

void PlayerGraphicsItem::setPlayerColor(const QColor& color) {
    m_color = color;
    update();
}

void PlayerGraphicsItem::setAnimationDuration(int ms) {
    if (m_posAnimation) {
        m_posAnimation->setDuration(ms);
    }
}

void PlayerGraphicsItem::updateState(const PlayerFrameData& pData, const QPointF& radarPos, double aimLineLength, bool isDimmed, bool isActive, bool isHovered) {
    if (pos() == QPointF(0, 0)) {
        setPos(radarPos.x(), radarPos.y());
    } else if (pos() != radarPos) {
        m_posAnimation->stop();
        m_posAnimation->setStartValue(pos());
        m_posAnimation->setEndValue(radarPos);
        m_posAnimation->start();
    }
    
    m_isDimmed = isDimmed;
    m_isActive = isActive;
    m_isHovered = isHovered;
    m_isAlive = pData.isAlive;
    
    if (pData.hp < m_hp && m_isAlive) {
        m_takingDamage = true;
        m_damageFlashTimer->start(250); // solid red for 250ms
    }
    m_hp = pData.hp;
    m_viewX = pData.viewX;
    
    m_activeWeapon = pData.activeWeapon;
    if (m_activeWeapon.startsWith("weapon_")) {
        m_activeWeapon = m_activeWeapon.mid(7);
    }
    m_isBlinded = pData.isBlinded;
    m_blindedForTicks = pData.blindedForTicks;
    m_hasBomb = pData.hasBomb;
    m_isDefusing = pData.isDefusing;
    m_tookMollyDamage = pData.tookMollyDamage;
    m_tookHEDamage = pData.tookHEDamage;
    
    if (m_isAlive && !m_isDimmed) {
        m_aimLine->setVisible(true);
        double rad = m_viewX * M_PI / 180.0;
        double endX = cos(rad) * aimLineLength;
        double endY = -sin(rad) * aimLineLength; // Qt Y is inverted relative to CS2 map Y
        m_aimLine->setPen(QPen(QColor(255, 255, 255, 100), 1));
        m_aimLine->setLine(0, 0, endX, endY);
    } else {
        m_aimLine->setVisible(false);
    }
    
    update();
}


QRectF PlayerGraphicsItem::boundingRect() const {
    return QRectF(-40, -40, 80, 80);
}

void PlayerGraphicsItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) {
    Q_UNUSED(option);
    Q_UNUSED(widget);
    
    painter->setRenderHint(QPainter::Antialiasing);
    
    QColor drawColor = m_color;
    QColor textColor(255, 255, 255);
    
    if (m_takingDamage && m_isAlive) {
        drawColor = QColor(255, 0, 0); // Solid red!
    }
    
    if (m_isAlive && m_isBlinded) {
        drawColor = QColor(255, 255, 255, drawColor.alpha()); // Whiter when flashed
        textColor = QColor(50, 50, 50);
    } else if (m_isAlive && m_tookMollyDamage) {
        drawColor = QColor(255, 50, 50, drawColor.alpha()); // Red when molly damage
    } else if (m_isAlive && m_tookHEDamage) {
        drawColor = QColor(255, 255, 0, drawColor.alpha()); // Yellower when HE damage
        textColor = QColor(0, 0, 0);
    }
    
    if (m_isDimmed) {
        drawColor.setAlpha(100);
        textColor.setAlpha(100);
    } else {
        drawColor.setAlpha(255);
    }
    
    if (!m_isAlive) {
        drawColor.setAlpha(60);
        textColor.setAlpha(60);
    }
    
    QPen strokePen(QColor(0, 0, 0, 200), 1);
    if (m_isAlive && m_hasBomb) {
        strokePen = QPen(Qt::white, 1.5);
    }
    
    painter->setBrush(drawColor);
    painter->setPen(strokePen);
    
    if (m_isDimmed) {
        painter->setPen(Qt::NoPen);
        painter->drawEllipse(QRectF(-4, -4, 8, 8)); // Smaller
    } else {
        if (m_isHovered || m_isActive) {
            painter->setPen(QPen(Qt::white, 2));
        }
        painter->drawEllipse(QRectF(-6, -6, 12, 12));
    }
    
    if (!m_isAlive) {
        painter->setPen(QPen(QColor(255, 255, 255, 100), 2));
        painter->drawLine(-5, -5, 5, 5);
        painter->drawLine(-5, 5, 5, -5);
        return; // Don't draw gizmos for dead players
    }
    
    if (m_isDimmed) return;

    QFont f = painter->font();
    f.setPixelSize(7);
    f.setBold(true);
    painter->setFont(f);

    if (m_isBlinded && m_blindedForTicks > 0) {
        painter->setPen(textColor);
        QString blindSecs = QString::number(ceil(m_blindedForTicks / 128.0));
        painter->drawText(QRectF(-6, -6, 12, 12), Qt::AlignCenter, blindSecs);
    } else {
        painter->setPen(Qt::white);
        painter->drawText(QRectF(-6, -6, 12, 12), Qt::AlignCenter, QString::number(m_playerIndex));
    }
    
    f.setPixelSize(8);
    f.setBold(true);
    painter->setFont(f);

    painter->setPen(textColor);
    QString initials = m_name.length() > 2 ? m_name.left(2).toUpper() : m_name.toUpper();
    painter->drawText(QRectF(-20, -18, 40, 10), Qt::AlignCenter, initials);
    
    double hpRatio = qMax(0, qMin(100, m_hp)) / 100.0;
    QRectF hpBgRect(-8, 8, 16, 2.5);
    QRectF hpFgRect(-8, 8, 16 * hpRatio, 2.5);
    
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 150));
    painter->drawRoundedRect(hpBgRect, 1, 1);
    
    QColor hpColor = QColor(76, 175, 80); // Green
    if (m_hp < 25) hpColor = QColor(226, 74, 74); // Red
    else if (m_hp < 50) hpColor = QColor(226, 185, 74); // Yellow
    
    painter->setBrush(hpColor);
    painter->drawRoundedRect(hpFgRect, 1, 1);

    if (!m_activeWeapon.isEmpty()) {
        f.setPixelSize(6);
        f.setBold(false);
        f.setItalic(true);
        painter->setFont(f);
        painter->setPen(QColor(200, 200, 200, 200));
        painter->drawText(QRectF(8, -4, 30, 8), Qt::AlignLeft | Qt::AlignVCenter, m_activeWeapon);
    }
    
    if (m_isDefusing) {
        f.setPixelSize(7);
        f.setBold(true);
        f.setItalic(false);
        painter->setFont(f);
        painter->setPen(QColor(76, 175, 80)); // Green text
        painter->drawText(QRectF(-20, 12, 40, 10), Qt::AlignCenter, "DEFUSING");
    }
}