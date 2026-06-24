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

// Assuming these match your types.ts



class PlayerWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlayerWidget(QWidget *parent = nullptr);
    ~PlayerWidget() = default;

    // Equivalent to your React props
    // Pass std::nullopt to trigger the "Loading" state
    void updateData(
        std::optional<PlayerFrameData> data, 
        Side side, 
        bool minimal, 
        bool hovered, 
        const QString& csVersion
    );

protected:
    // We use this to draw the health bar background perfectly behind the text
    void paintEvent(QPaintEvent *event) override;

private:
    void setupUi();
    void clearWeaponIcons();
    void addIconToLayout(QHBoxLayout* layout, const QString& iconName, int size = 20);

    // Layouts
    QVBoxLayout *m_mainLayout;
    QHBoxLayout *m_topRowLayout;    // Holds Name and Cash
    QHBoxLayout *m_bottomRowLayout; // Holds Armor and Weapons

    // UI Elements
    QLabel *m_nameLabel;
    QLabel *m_cashLabel;
    QLabel *m_armorIconLabel;
    
    // Container for dynamic weapon/utility icons
    QWidget *m_weaponsContainer;
    QHBoxLayout *m_weaponsLayout;

    // State for the paintEvent
    int m_currentHp;
    Side m_currentSide;
    bool m_isAlive;
    bool m_isLoading;
    bool m_isMinimal;
};

#endif // PLAYERWIDGET_H