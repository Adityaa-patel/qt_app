#ifndef PLAYERGRAPHICSITEM_H
#define PLAYERGRAPHICSITEM_H

#include <QGraphicsObject>
#include <QGraphicsLineItem>
#include <QPropertyAnimation>
#include <QColor>
#include <QTimer>
#include "../models/framedata.h"

class PlayerGraphicsItem : public QGraphicsObject {
    Q_OBJECT

public:
    PlayerGraphicsItem(qint64 steamID, const QString &name, int playerIndex, QGraphicsItem *parent = nullptr);
    ~PlayerGraphicsItem();

    void updateState(const PlayerFrameData& pData, const QPointF& radarPos, double aimLineLength, bool isDimmed, bool isActive, bool isHovered);
    void setPlayerColor(const QColor &color);
    void setAnimationDuration(int ms);
    
    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

signals:
    void playerHoverStarted(const QString& matchID, int roundNum, qint64 steamID);
    void playerHoverEnded(const QString& matchID, int roundNum, qint64 steamID);
    void playerClicked(const QString& matchID, int roundNum, qint64 steamID);
    void clicked(qint64 steamID);

protected:
    void hoverEnterEvent(QGraphicsSceneHoverEvent *event) override;
    void hoverLeaveEvent(QGraphicsSceneHoverEvent *event) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;

private:
    qint64 m_steamID;
    QString m_name;
    int m_playerIndex;
    QColor m_color;
    
    bool m_isDimmed;
    bool m_isActive;
    bool m_isHovered;
    bool m_isAlive;
    int m_hp;
    double m_viewX;
    
    QString m_activeWeapon;
    bool m_isBlinded;
    int m_blindedForTicks;
    bool m_hasBomb;
    bool m_isDefusing;
    bool m_tookMollyDamage;
    bool m_tookHEDamage;
    
    QPropertyAnimation *m_posAnimation;
    QTimer *m_damageFlashTimer;
    bool m_takingDamage;
    QGraphicsLineItem *m_aimLine;
};

#endif // PLAYERGRAPHICSITEM_H