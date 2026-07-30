#ifndef TIMELINEEVENTSWIDGET_H
#define TIMELINEEVENTSWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QString>

class TimelineEventsWidget : public QWidget {
    Q_OBJECT

public:
    explicit TimelineEventsWidget(QWidget *parent = nullptr);
    ~TimelineEventsWidget() = default;

    void loadEvents(const QString& csvPath);
    void loadEventsForRound(const QString& csvPath, int startTick, int endTick);
    void clearEvents();

signals:
    void eventClicked(int jumpTick);

private slots:
    void onCellClicked(int row, int column);

private:
    QTableWidget *m_tableWidget;
};

#endif // TIMELINEEVENTSWIDGET_H
