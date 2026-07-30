#include "TimelineEventsWidget.h"
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QHeaderView>
#include <QDebug>

TimelineEventsWidget::TimelineEventsWidget(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(3);
    m_tableWidget->setHorizontalHeaderLabels({"Time", "Event", "Players"});
    m_tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->verticalHeader()->setVisible(false);

    layout->addWidget(m_tableWidget);

    connect(m_tableWidget, &QTableWidget::cellClicked, this, &TimelineEventsWidget::onCellClicked);
    
    setStyleSheet("QTableWidget { background-color: #111115; color: #a0a0a5; border: none; }"
                  "QHeaderView::section { background-color: #262631; color: #ffffff; border: 1px solid #2d2d37; }");
}

void TimelineEventsWidget::clearEvents() {
    m_tableWidget->setRowCount(0);
}

void TimelineEventsWidget::loadEvents(const QString& csvPath) {
    clearEvents();
    
    QFile file(csvPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "TimelineEventsWidget: Failed to open CSV file:" << csvPath;
        return;
    }

    QTextStream in(&file);
    QString headerLine = in.readLine(); // skip header
    int tickIndex = -1, timeIndex = -1, typeIndex = -1;
    int attackerIndex = -1, victimIndex = -1;
    
    if (!headerLine.isEmpty()) {
        QStringList headers = headerLine.split(',');
        tickIndex = headers.indexOf("tick");
        timeIndex = headers.indexOf("timestamp");
        typeIndex = headers.indexOf("event_type");
        attackerIndex = headers.indexOf("attacker");
        victimIndex = headers.indexOf("victim");
    }

    if (tickIndex == -1 || timeIndex == -1 || typeIndex == -1 || attackerIndex == -1 || victimIndex == -1) {
        qDebug() << "TimelineEventsWidget: Missing required columns in CSV.";
        return;
    }

    int row = 0;
    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(',');
        if (parts.size() <= qMax(tickIndex, qMax(timeIndex, qMax(typeIndex, qMax(attackerIndex, victimIndex))))) {
            continue;
        }

        QString tickStr = parts[tickIndex];
        QString timeStr = parts[timeIndex];
        QString typeStr = parts[typeIndex];
        QString playersStr = parts[attackerIndex] + " vs " + parts[victimIndex];

        m_tableWidget->insertRow(row);

        QTableWidgetItem *timeItem = new QTableWidgetItem(timeStr);
        timeItem->setData(Qt::UserRole, tickStr.toInt()); // store tick data
        
        QTableWidgetItem *typeItem = new QTableWidgetItem(typeStr);
        QTableWidgetItem *playersItem = new QTableWidgetItem(playersStr);

        m_tableWidget->setItem(row, 0, timeItem);
        m_tableWidget->setItem(row, 1, typeItem);
        m_tableWidget->setItem(row, 2, playersItem);

        row++;
    }
}

void TimelineEventsWidget::loadEventsForRound(const QString& csvPath, int startTick, int endTick) {
    clearEvents();
    
    QFile file(csvPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "TimelineEventsWidget: Failed to open CSV file:" << csvPath;
        return;
    }

    QTextStream in(&file);
    QString headerLine = in.readLine(); // skip header
    int tickIndex = -1, timeIndex = -1, typeIndex = -1;
    int attackerIndex = -1, victimIndex = -1;
    
    if (!headerLine.isEmpty()) {
        QStringList headers = headerLine.split(',');
        tickIndex = headers.indexOf("tick");
        timeIndex = headers.indexOf("timestamp");
        typeIndex = headers.indexOf("event_type");
        attackerIndex = headers.indexOf("attacker");
        victimIndex = headers.indexOf("victim");
    }

    if (tickIndex == -1 || timeIndex == -1 || typeIndex == -1 || attackerIndex == -1 || victimIndex == -1) {
        qDebug() << "TimelineEventsWidget: Missing required columns in CSV.";
        return;
    }

    int row = 0;
    while (!in.atEnd()) {
        QString line = in.readLine();
        QStringList parts = line.split(',');
        if (parts.size() <= qMax(tickIndex, qMax(timeIndex, qMax(typeIndex, qMax(attackerIndex, victimIndex))))) {
            continue;
        }

        QString tickStr = parts[tickIndex];
        int tickVal = tickStr.toInt();
        
        if (tickVal < startTick || tickVal > endTick) {
            continue;
        }

        QString timeStr = parts[timeIndex];
        QString typeStr = parts[typeIndex];
        QString playersStr = parts[attackerIndex] + " vs " + parts[victimIndex];

        m_tableWidget->insertRow(row);

        QTableWidgetItem *timeItem = new QTableWidgetItem(timeStr);
        timeItem->setData(Qt::UserRole, tickVal);
        
        QTableWidgetItem *typeItem = new QTableWidgetItem(typeStr);
        QTableWidgetItem *playersItem = new QTableWidgetItem(playersStr);

        m_tableWidget->setItem(row, 0, timeItem);
        m_tableWidget->setItem(row, 1, typeItem);
        m_tableWidget->setItem(row, 2, playersItem);

        row++;
    }
}

void TimelineEventsWidget::onCellClicked(int row, int column) {
    QTableWidgetItem *item = m_tableWidget->item(row, 0);
    if (item) {
        int exactTick = item->data(Qt::UserRole).toInt();
        // Subtract 2 seconds worth of ticks (128 ticks assuming 64 tickrate)
        int targetTick = qMax(0, exactTick - 128);
        emit eventClicked(targetTick);
    }
}
