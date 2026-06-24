#ifndef PLAYERINFOWIDGET_H
#define PLAYERINFOWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QString>
#include "../models/framedata.h"

class PlayerInfoWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlayerInfoWidget(QWidget *parent = nullptr);
    ~PlayerInfoWidget() = default;

    void updateData(const FrameData &frame);

private:
    struct PlayerRow {
        QWidget* container;
        QLabel* nameLabel;
        QLabel* cashLabel;
        QLabel* hpLabel;
        QProgressBar* hpBar;
        QLabel* weaponLabel;
    };

    QVBoxLayout *m_mainLayout;
    
    QLabel* m_tTeamLabel;
    QVector<PlayerRow> m_tRows;
    
    QLabel* m_ctTeamLabel;
    QVector<PlayerRow> m_ctRows;
    
    PlayerRow createPlayerRow();
    void updateRow(PlayerRow& row, const PlayerFrameData& player, int index);
};

#endif // PLAYERINFOWIDGET_H
