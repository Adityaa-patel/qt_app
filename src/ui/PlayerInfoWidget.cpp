#include "PlayerInfoWidget.h"
#include <QProgressBar>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>

PlayerInfoWidget::PlayerInfoWidget(QWidget *parent) 
    : QWidget(parent)
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);
    m_mainLayout->setSpacing(5);
    
    m_tTeamLabel = new QLabel("TERRORISTS");
    m_tTeamLabel->setStyleSheet("color: #e0a639; font-weight: bold; font-size: 13px; letter-spacing: 1px;");
    m_mainLayout->addWidget(m_tTeamLabel);
    
    for (int i = 0; i < 5; ++i) {
        PlayerRow row = createPlayerRow();
        m_tRows.append(row);
        m_mainLayout->addWidget(row.container);
    }
    
    m_mainLayout->addSpacing(15);
    
    m_ctTeamLabel = new QLabel("COUNTER-TERRORISTS");
    m_ctTeamLabel->setStyleSheet("color: #0078d7; font-weight: bold; font-size: 13px; letter-spacing: 1px;");
    m_mainLayout->addWidget(m_ctTeamLabel);
    
    for (int i = 0; i < 5; ++i) {
        PlayerRow row = createPlayerRow();
        m_ctRows.append(row);
        m_mainLayout->addWidget(row.container);
    }
    
    m_mainLayout->addStretch();
    setStyleSheet("PlayerInfoWidget { background-color: #15151a; font-family: 'Inter', sans-serif; }");
}

PlayerInfoWidget::PlayerRow PlayerInfoWidget::createPlayerRow() {
    PlayerRow row;
    row.container = new QWidget();
    row.container->setStyleSheet("QWidget { background-color: #212129; border: 1px solid #2d2d37; border-radius: 4px; }");
    row.container->setMinimumHeight(45);
    
    QHBoxLayout* hLayout = new QHBoxLayout(row.container);
    hLayout->setContentsMargins(8, 4, 8, 4);
    hLayout->setSpacing(10);
    
    row.nameLabel = new QLabel("Player");
    row.nameLabel->setStyleSheet("color: #ffffff; font-weight: bold; font-size: 12px; border: none;");
    row.nameLabel->setFixedWidth(100);
    
    row.cashLabel = new QLabel("$0");
    row.cashLabel->setStyleSheet("color: #00ff66; font-weight: bold; font-size: 11px; border: none;");
    row.cashLabel->setFixedWidth(50);
    
    row.hpLabel = new QLabel("HP:");
    row.hpLabel->setStyleSheet("color: #a0a0a5; font-size: 10px; font-weight: bold; border: none;");
    row.hpLabel->setFixedWidth(25);
    
    row.hpBar = new QProgressBar();
    row.hpBar->setMaximum(100);
    row.hpBar->setTextVisible(false);
    row.hpBar->setFixedHeight(6);
    row.hpBar->setFixedWidth(80);
    row.hpBar->setStyleSheet(
        "QProgressBar { background-color: #1c1c24; border: none; border-radius: 3px; text-align: center; }"
        "QProgressBar::chunk { background-color: #ff4444; border-radius: 3px; }"
    );
    
    row.weaponLabel = new QLabel("");
    row.weaponLabel->setStyleSheet("color: #a0a0a5; font-style: italic; font-size: 10px; border: none;");
    row.weaponLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    row.weaponLabel->setFixedWidth(70);
    
    hLayout->addWidget(row.nameLabel);
    hLayout->addWidget(row.cashLabel);
    hLayout->addWidget(row.hpLabel);
    hLayout->addWidget(row.hpBar);
    hLayout->addWidget(row.weaponLabel);
    
    return row;
}

void PlayerInfoWidget::updateData(const FrameData &frame) {
    for (int i = 0; i < 5; ++i) {
        if (i < frame.t.players.size()) {
            updateRow(m_tRows[i], frame.t.players[i], i + 1);
            m_tRows[i].container->setVisible(true);
        } else {
            m_tRows[i].container->setVisible(false);
        }
    }
    
    for (int i = 0; i < 5; ++i) {
        if (i < frame.ct.players.size()) {
            updateRow(m_ctRows[i], frame.ct.players[i], i + 1);
            m_ctRows[i].container->setVisible(true);
        } else {
            m_ctRows[i].container->setVisible(false);
        }
    }
}

void PlayerInfoWidget::updateRow(PlayerRow& row, const PlayerFrameData& player, int index) {
    if (!player.isAlive) {
        row.container->setStyleSheet("QWidget { background-color: #15151a; border: 1px dashed #2d2d37; border-radius: 4px; }");
        row.nameLabel->setStyleSheet("color: #666666; font-weight: normal; text-decoration: line-through; border: none;");
        row.cashLabel->setStyleSheet("color: #444444; border: none;");
        row.hpLabel->setStyleSheet("color: #444444; border: none;");
        row.weaponLabel->setText("");
        row.hpBar->setValue(0);
        row.hpBar->setStyleSheet(
            "QProgressBar { background-color: transparent; border: none; }"
        );
    } else {
        QString bgColor = "#212129";
        if (player.isBlinded) {
            bgColor = "#5a606b"; // Lighter grey for flash
        } else if (player.tookMollyDamage) {
            bgColor = "#521c1c"; // Dark red for molly
        } else if (player.tookHEDamage) {
            bgColor = "#4f4f1d"; // Dark yellow for HE grenade
        }
        
        row.container->setStyleSheet(QString("QWidget { background-color: %1; border: 1px solid #2d2d37; border-radius: 4px; }").arg(bgColor));
        row.nameLabel->setStyleSheet("color: #ffffff; font-weight: bold; font-size: 12px; border: none;");
        row.cashLabel->setStyleSheet("color: #00ff66; font-weight: bold; font-size: 11px; border: none;");
        row.hpLabel->setStyleSheet("color: #a0a0a5; font-size: 10px; font-weight: bold; border: none;");
        
        QString weaponName = player.activeWeapon;
        if (weaponName.startsWith("weapon_")) {
            weaponName = weaponName.mid(7);
        }
        row.weaponLabel->setText(weaponName);
        
        row.hpBar->setValue(player.hp);
        
        QString barColor = "#00ff66"; // Green
        if (player.hp <= 20) barColor = "#ff4444"; // Red
        else if (player.hp <= 50) barColor = "#ffaa00"; // Yellow
        
        row.hpBar->setStyleSheet(
            QString("QProgressBar { background-color: #1c1c24; border: none; border-radius: 3px; text-align: center; }"
                    "QProgressBar::chunk { background-color: %1; border-radius: 3px; }").arg(barColor)
        );
    }
    
    row.nameLabel->setText(QString("[%1] %2").arg(index).arg(player.name));
    row.cashLabel->setText(QString("$%1").arg(player.cash));
}
