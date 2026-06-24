#include "PlayerWidget.h"
#include <QPainter>
#include <algorithm>

// --- Helper Maps (Replacing your weapons.ts imports) ---
bool isPrimaryWeapon(const QString& name) {
    // Implement your lookup here
    return name.contains("AK") || name.contains("M4") || name.contains("AWP"); 
}

bool isSecondaryWeapon(const QString& name) {
    return name.contains("Glock") || name.contains("USP") || name.contains("Deagle");
}

bool isUtility(const QString& name) {
    return name.contains("Grenade") || name.contains("Flashbang") || name.contains("Molotov") || name.contains("Smoke");
}

QString getWeaponIconPath(const QString& name) {
    // Assumes you have your SVGs/PNGs compiled into Qt Resources (.qrc)
    return QString(":/items/%1.svg").arg(name.toLower().replace(" ", "_"));
}
// -------------------------------------------------------

PlayerWidget::PlayerWidget(QWidget *parent) : QWidget(parent) {
    setupUi();
}

void PlayerWidget::setupUi() {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(5, 5, 5, 5);
    m_mainLayout->setSpacing(2);

    // Top Row (Name & Cash)
    m_topRowLayout = new QHBoxLayout();
    m_nameLabel = new QLabel(this);
    m_nameLabel->setStyleSheet("font-weight: bold; color: white;");
    
    m_cashLabel = new QLabel(this);
    m_cashLabel->setStyleSheet("color: #4CAF50; font-weight: bold;");
    m_cashLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_topRowLayout->addWidget(m_nameLabel, 1);
    m_topRowLayout->addWidget(m_cashLabel);
    m_mainLayout->addLayout(m_topRowLayout);

    // Bottom Row (Armor & Weapons)
    m_bottomRowLayout = new QHBoxLayout();
    
    m_armorIconLabel = new QLabel(this);
    m_bottomRowLayout->addWidget(m_armorIconLabel);

    m_weaponsContainer = new QWidget(this);
    m_weaponsLayout = new QHBoxLayout(m_weaponsContainer);
    m_weaponsLayout->setContentsMargins(0, 0, 0, 0);
    m_weaponsLayout->setSpacing(2);
    
    m_bottomRowLayout->addWidget(m_weaponsContainer, 1, Qt::AlignRight);
    m_mainLayout->addLayout(m_bottomRowLayout);

    // Default state
    m_isLoading = true;
    m_currentHp = 0;
}

void PlayerWidget::updateData(std::optional<PlayerFrameData> data, Side side, bool minimal, bool hovered, const QString& csVersion) {
    m_isMinimal = minimal;
    m_currentSide = side;
    
    // Toggle Bottom Row based on minimal mode
    m_armorIconLabel->setVisible(!minimal);
    
    if (!data.has_value()) {
        // --- LOADING STATE ---
        m_isLoading = true;
        m_isAlive = false;
        m_nameLabel->setText("↻ Loading..."); // Replace with QMovie for spinning if desired
        m_nameLabel->setStyleSheet("color: #666666;");
        m_cashLabel->setText("");
        clearWeaponIcons();
        update(); // Trigger repaint
        return;
    }

    // --- LOADED STATE ---
    m_isLoading = false;
    const PlayerFrameData& p = data.value();
    
    m_currentHp = p.hp;
    m_isAlive = p.isAlive;

    // Text & Colors
    m_nameLabel->setText(p.name);
    m_cashLabel->setText(QString("$%1").arg(p.cash));

    if (!m_isAlive) {
        m_nameLabel->setStyleSheet("color: #777777;");
        m_cashLabel->setText(""); // Hide cash if dead
    } else {
        m_nameLabel->setStyleSheet("color: white; font-weight: bold;");
        m_cashLabel->setStyleSheet("color: #4CAF50; font-weight: bold;");
    }

    // Armor Icon Logic (Assuming you have these icons in resources)
    if (p.isAlive) {
        if (p.armor == 0 && !p.hasHelmet) {
            m_armorIconLabel->setPixmap(QPixmap(":/icons/shield_empty.png").scaled(16, 16));
        } else if (p.armor > 0 && !p.hasHelmet) {
            m_armorIconLabel->setPixmap(QPixmap(":/icons/shield_half.png").scaled(16, 16));
        } else if (p.armor > 0 && p.hasHelmet) {
            m_armorIconLabel->setPixmap(QPixmap(":/icons/shield_full.png").scaled(16, 16));
        }
    } else {
        m_armorIconLabel->clear();
    }

    // Weapon Parsing Logic
    clearWeaponIcons();
    
    if (p.isAlive) {
        QString primary, secondary;
        QVector<InventoryItem> utilities;

        for (const auto& item : p.inventory) {
            if (isPrimaryWeapon(item.weaponName)) primary = item.weaponName;
            else if (isSecondaryWeapon(item.weaponName)) secondary = item.weaponName;
            else if (isUtility(item.weaponName)) {
                if (csVersion == "cs2" && item.weaponName == "C4") continue;
                utilities.append(item);
            }
        }

        // 1. Draw Utilities
        // (React code sorts them, assuming a basic alphabetical sort here)
        std::sort(utilities.begin(), utilities.end(), [](const InventoryItem& a, const InventoryItem& b){
            return a.weaponName < b.weaponName;
        });

        for (const auto& util : utilities) {
            // CS2 vs CSGO ammo logic
            int totalAmmo = (csVersion == "cs2") ? util.ammoInMagazine : (util.ammoInMagazine + util.ammoInReserve);
            for (int i = 0; i < totalAmmo; ++i) {
                addIconToLayout(m_weaponsLayout, util.weaponName, 16);
            }
        }

        // 2. Draw Primary/Secondary Weapon
        QString mainWeapon = !primary.isEmpty() ? primary : secondary;
        if (!mainWeapon.isEmpty()) {
            addIconToLayout(m_weaponsLayout, mainWeapon, 30);
        }

        // 3. Draw Bomb / Defuser
        if (p.hasBomb) addIconToLayout(m_weaponsLayout, "weapon_c4", 20);
        if (p.hasDefuse) addIconToLayout(m_weaponsLayout, "item_defuser", 16);
    }

    update(); // Trigger the paintEvent to redraw the health background
}

void PlayerWidget::clearWeaponIcons() {
    QLayoutItem *child;
    while ((child = m_weaponsLayout->takeAt(0)) != nullptr) {
        delete child->widget();
        delete child;
    }
}

void PlayerWidget::addIconToLayout(QHBoxLayout* layout, const QString& iconName, int size) {
    QLabel *iconLabel = new QLabel(this);
    QPixmap pixmap(getWeaponIconPath(iconName));
    iconLabel->setPixmap(pixmap.scaledToHeight(size, Qt::SmoothTransformation));
    layout->addWidget(iconLabel);
}

void PlayerWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    
    // Base Background (Dark Gray)
    painter.fillRect(rect(), QColor("#222222"));

    if (m_isLoading) {
        painter.fillRect(rect(), QColor("#333333")); // Loading state bg
        return;
    }

    if (m_isAlive) {
        // Draw the Health Bar Background
        QColor healthColor = (m_currentSide == Side::CT) ? QColor("#4B7B9C") : QColor("#AD843D"); // Blue or Gold
        
        int healthWidth = static_cast<int>(width() * (m_currentHp / 100.0));
        
        // Draw the colored bar perfectly behind the text/layouts!
        painter.fillRect(QRect(0, 0, healthWidth, height()), healthColor);
    } else {
        // Dead state
        painter.fillRect(rect(), QColor("#1A1A1A"));
    }
}