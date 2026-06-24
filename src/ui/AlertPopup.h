#ifndef ALERTPOPUP_H
#define ALERTPOPUP_H

#include <QWidget>
#include <QString>
#include <QTimer>
#include <QPropertyAnimation>
#include <QLabel>
#include <QVBoxLayout>

class AlertPopup : public QWidget {
    Q_OBJECT
public:
    explicit AlertPopup(QWidget *parent = nullptr);
    void showAlert(const QString &text, int delay = 2200, const QString &bgColor = "#6c757d", const QString &borderColor = "#5c636a");

private slots:
    void fadeOut();
    void closePopup();

private:
    QLabel *messageLabel;
    QTimer *timer;
    QPropertyAnimation *animation;
};

#endif