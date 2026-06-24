#ifndef RECORDINGBUTTONWIDGET_H
#define RECORDINGBUTTONWIDGET_H

#include <QToolButton>

class RecordingButtonWidget : public QToolButton {
    Q_OBJECT

public:
    explicit RecordingButtonWidget(QWidget *parent = nullptr);
    ~RecordingButtonWidget() = default;

    // Equivalent to your React props
    void setActive(bool isActive);
    void setPremiumStatus(bool isPremium);

signals:
    // Replaces the onToggle prop and Modal visibility state
    void toggledState(bool isActive);
    void upgradeModalRequested();

private slots:
    void onButtonClicked(bool checked);

private:
    bool m_isPremium;
};

#endif // RECORDINGBUTTONWIDGET_H