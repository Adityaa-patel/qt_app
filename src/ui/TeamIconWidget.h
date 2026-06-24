#ifndef TEAMICONWIDGET_H
#define TEAMICONWIDGET_H

#include <QWidget>
#include <QString>
#include <QPixmap>
#include <QColor>

class TeamIconWidget : public QWidget {
    Q_OBJECT

public:
    explicit TeamIconWidget(QWidget *parent = nullptr);
    ~TeamIconWidget() = default;

    // Equivalent to your React props
    void setTeamData(const QString& name, const QString& flag = "", int size = 20, double opacity = 1.0);

protected:
    // This is where the actual rendering happens
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_name;
    QString m_flag;
    int m_iconSize;
    double m_opacity;
    
    QPixmap m_logoPixmap;
    bool m_hasLogo;

    // Procedural generation helpers
    int hashString(const QString& str) const;
    QColor getTeamColor(const QString& teamName) const;
};

#endif // TEAMICONWIDGET_H