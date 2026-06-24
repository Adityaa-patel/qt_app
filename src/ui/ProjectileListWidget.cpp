#include "ProjectileListWidget.h"
#include <QHeaderView>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QIcon>
#include <algorithm>

ProjectileListWidget::ProjectileListWidget(QWidget *parent) : QWidget(parent) {
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_table = new QTableWidget(0, 5, this);
    setupTable();
    layout->addWidget(m_table);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setAlignment(Qt::AlignCenter);
    m_summaryLabel->setStyleSheet("color: #AAAAAA; margin-top: 5px;");
    layout->addWidget(m_summaryLabel);

    m_replayButton = new QPushButton("▶ Replay all", this);
    m_replayButton->setMinimumHeight(38);
    m_replayButton->setStyleSheet("QPushButton { background-color: #2D2D2D; color: white; border-radius: 4px; }");
    connect(m_replayButton, &QPushButton::clicked, this, &ProjectileListWidget::replayAllRequested);
    layout->addWidget(m_replayButton);

    QLabel *infoLabel1 = new QLabel("ALT + click to remove an item", this);
    infoLabel1->setStyleSheet("color: #777777; font-size: 10px;");
    layout->addWidget(infoLabel1);

    QLabel *infoLabel2 = new QLabel("Tip: Switch to Default or Heatmap mode to analyse the selected rounds only.", this);
    infoLabel2->setStyleSheet("color: #777777; font-size: 10px;");
    infoLabel2->setWordWrap(true);
    layout->addWidget(infoLabel2);

    connect(m_table, &QTableWidget::cellClicked, this, &ProjectileListWidget::onCellClicked);
    connect(m_table, &QTableWidget::cellEntered, this, &ProjectileListWidget::onCellEntered);
}

void ProjectileListWidget::setupTable() {
    m_table->setHorizontalHeaderLabels({"Player", "Time", "Rnd", "Vs", ""});
    
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); // Player name stretches
    m_table->setShowGrid(false);
    
    m_table->setMouseTracking(true); 
}

void ProjectileListWidget::updateData(const QMap<int, ProjectileInfo>& selectedProjectiles, int totalRoundCount, const QString& csVersion) {
    m_currentData = selectedProjectiles;
    m_table->setRowCount(0); // Clear existing

    if (selectedProjectiles.isEmpty()) {
        m_summaryLabel->setText("0 throws, 0 rounds (0%)");
        return;
    }

    QList<ProjectileInfo> sortedList = selectedProjectiles.values();
    std::sort(sortedList.begin(), sortedList.end(), [](const ProjectileInfo& a, const ProjectileInfo& b) {
        return a.startTick < b.startTick;
    });

    QSet<QString> uniqueRounds;

    for (int i = 0; i < sortedList.size(); ++i) {
        const ProjectileInfo& p = sortedList[i];
        m_table->insertRow(i);

        QTableWidgetItem *playerItem = new QTableWidgetItem(p.thrower.name);
        playerItem->setData(Qt::UserRole, p.uniqueID); 
        
        QTableWidgetItem *timeItem = new QTableWidgetItem(formatTime(p.startTick, csVersion));
        timeItem->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *rndItem = new QTableWidgetItem(QString("%1").arg(p.roundNum, 2, 10, QChar('0')));
        rndItem->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *vsItem = new QTableWidgetItem(p.opponentKey);
        vsItem->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *iconItem = new QTableWidgetItem();
        QString iconPath = QString(":/items/weapons/%1.png").arg(p.projectileType.replace(" ", "_").toLower());
        iconItem->setIcon(QIcon(iconPath));

        m_table->setItem(i, 0, playerItem);
        m_table->setItem(i, 1, timeItem);
        m_table->setItem(i, 2, rndItem);
        m_table->setItem(i, 3, vsItem);
        m_table->setItem(i, 4, iconItem);

        uniqueRounds.insert(QString("%1-%2-%3").arg(p.matchId, p.mapName, QString::number(p.roundNum)));
    }

    double percentage = (totalRoundCount > 0) ? (static_cast<double>(uniqueRounds.size()) / totalRoundCount * 100.0) : 0;
    m_summaryLabel->setText(QString("%1 throws, %2 rounds (%3%)")
        .arg(sortedList.size())
        .arg(uniqueRounds.size())
        .arg(qRound(percentage)));
}

void ProjectileListWidget::onCellClicked(int row, int column) {
    Q_UNUSED(column);
    
    int key = m_table->item(row, 0)->data(Qt::UserRole).toInt();
    
    if (!m_currentData.contains(key)) return;
    const ProjectileInfo& p = m_currentData[key];

    Qt::KeyboardModifiers mods = QGuiApplication::keyboardModifiers();

    if (mods & Qt::AltModifier) {
        emit projectileRemoved(key);
    } else if (mods & Qt::ControlModifier) {
        QString roundId = QString("%1.%2.%3").arg(p.matchId, p.mapName, QString::number(p.roundNum));
        emit projectileClicked(key, roundId, p.thrower.steamID); 
    } else {
        QString roundId = QString("%1.%2.%3").arg(p.matchId, p.mapName, QString::number(p.roundNum));
        emit projectileClicked(key, roundId, p.thrower.steamID);
    }
}

void ProjectileListWidget::onCellEntered(int row, int column) {
    Q_UNUSED(column);
    int key = m_table->item(row, 0)->data(Qt::UserRole).toInt();
    emit projectileHovered(key);
}

void ProjectileListWidget::leaveEvent(QEvent *event) {
    emit projectileHoverCleared();
    QWidget::leaveEvent(event);
}

QString ProjectileListWidget::formatTime(int tick, const QString& csVersion) {
    int tickRate = (csVersion == "csgo") ? 128 : 64;
    int seconds = tick / tickRate;
    int m = seconds / 60;
    int s = seconds % 60;
    return QString("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}