#ifndef PLAYERWIDGET_H
#define PLAYERWIDGET_H
#include "CS2Types.h"

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QVector>
#include <QString>
#include <QPixmap>
#include <optional>




class PlayerWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlayerWidget(QWidget *parent = nullptr);
    ~PlayerWidget() = default;

    void updateData(
        std::optional<PlayerFrameData> data, 
        Side side, 
        bool minimal, 
        bool hovered, 
        const QString& csVersion
    );

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void setupUi();
    void clearWeaponIcons();
    void addIconToLayout(QHBoxLayout* layout, const QString& iconName, int size = 20);

    QVBoxLayout *m_mainLayout;
    QHBoxLayout *m_topRowLayout;    // Holds Name and Cash
    QHBoxLayout *m_bottomRowLayout; // Holds Armor and Weapons

    QLabel *m_nameLabel;
    QLabel *m_cashLabel;
    QLabel *m_armorIconLabel;
    
    QWidget *m_weaponsContainer;
    QHBoxLayout *m_weaponsLayout;

    int m_currentHp;
    Side m_currentSide;
    bool m_isAlive;
    bool m_isLoading;
    bool m_isMinimal;
};

#endif // PLAYERWIDGET_H