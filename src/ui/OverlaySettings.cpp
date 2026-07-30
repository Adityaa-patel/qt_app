/*
 * OverlaySettings.cpp
 * ────────────────────
 * Implementation of the OverlaySettingsPanel floating widget.
 *
 * Design decisions:
 *   • Uses a dark-themed QWidget (no QDialog) so it can float non-modally
 *     next to the map during replay.
 *   • Each checkbox is directly connected to a bool field in m_settings
 *     via a lambda; no manual sync needed.
 *   • The panel is divided into three sections with subtle separators:
 *     Grenades, Visibility FX, and Player Info.
 */

#include "OverlaySettings.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QCheckBox>

// ─── OverlaySettingsPanel ─────────────────────────────────────────────────────

OverlaySettingsPanel::OverlaySettingsPanel(QWidget* parent)
    : QWidget(parent, Qt::Tool | Qt::WindowStaysOnTopHint)
{
    setWindowTitle("Overlay Settings");
    setMinimumWidth(240);
    setObjectName("OverlaySettingsPanel");

    // Dark themed stylesheet
    setStyleSheet(R"(
        #OverlaySettingsPanel {
            background-color: #1a1a2e;
            border: 1px solid #3a3a5c;
            border-radius: 8px;
        }
        QLabel#sectionLabel {
            color: #7b8cde;
            font-size: 10px;
            font-weight: bold;
            text-transform: uppercase;
            letter-spacing: 1px;
            padding-top: 4px;
        }
        QLabel#titleLabel {
            color: #e0e0ff;
            font-size: 13px;
            font-weight: bold;
            padding-bottom: 4px;
        }
        QCheckBox {
            color: #c8cfe8;
            font-size: 11px;
            spacing: 8px;
            padding: 2px 0;
        }
        QCheckBox::indicator {
            width: 14px;
            height: 14px;
            border-radius: 3px;
            border: 1px solid #4a4a7a;
            background-color: #12122a;
        }
        QCheckBox::indicator:checked {
            background-color: #5b6bde;
            border-color: #7b8cee;
            image: none;
        }
        QCheckBox::indicator:hover {
            border-color: #8b9cee;
        }
        QFrame#separator {
            color: #2a2a4a;
            background-color: #2a2a4a;
        }
    )");

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(14, 12, 14, 14);
    rootLayout->setSpacing(4);

    // ── Title ─────────────────────────────────────────────────────────────────
    auto* title = new QLabel("Replay Overlay Settings", this);
    title->setObjectName("titleLabel");
    QFont tf = title->font();
    tf.setBold(true);
    title->setFont(tf);
    rootLayout->addWidget(title);

    rootLayout->addWidget(makeSeparator());

    // ── Section: Grenades ─────────────────────────────────────────────────────
    rootLayout->addWidget(makeSectionLabel("Grenades & Utility"));
    addCheck(rootLayout, "Smoke Clouds",          m_settings.showSmokes);
    addCheck(rootLayout, "Molotov / Fire Zones",  m_settings.showFires);
    addCheck(rootLayout, "Flashbang Circles",     m_settings.showFlashes);
    addCheck(rootLayout, "HE Grenade Blasts",     m_settings.showNades);
    addCheck(rootLayout, "Throw Trajectories",    m_settings.showTrajectories);

    rootLayout->addSpacing(4);
    rootLayout->addWidget(makeSeparator());

    // ── Section: Visibility FX ────────────────────────────────────────────────
    rootLayout->addWidget(makeSectionLabel("Visibility FX (Experimental — opt-in)"));
    addCheck(rootLayout, "Flash Light Cone (wall-aware)",  m_settings.showFlashOcclusion);
    addCheck(rootLayout, "Smoke Wall Occlusion",           m_settings.showSmokeOcclusion);

    rootLayout->addSpacing(4);
    rootLayout->addWidget(makeSeparator());

    // ── Section: Player Info ──────────────────────────────────────────────────
    rootLayout->addWidget(makeSectionLabel("Player Information"));
    addCheck(rootLayout, "Aim / View Lines",      m_settings.showAimLines);
    addCheck(rootLayout, "Player Name Tags",      m_settings.showPlayerNames);
    addCheck(rootLayout, "Health Bars",           m_settings.showHealthBars);
    addCheck(rootLayout, "Weapon Labels",         m_settings.showWeaponLabels);

    rootLayout->addSpacing(4);
    rootLayout->addWidget(makeSeparator());

    // ── Section: Map Elements ─────────────────────────────────────────────────
    rootLayout->addWidget(makeSectionLabel("Map Elements"));
    addCheck(rootLayout, "Bomb Indicator",        m_settings.showBomb);
    addCheck(rootLayout, "Position Heatmap",      m_settings.showHeatmap);

    rootLayout->addStretch();
}

// ─── Helpers ──────────────────────────────────────────────────────────────────

QFrame* OverlaySettingsPanel::makeSeparator()
{
    auto* sep = new QFrame();
    sep->setObjectName("separator");
    sep->setFrameShape(QFrame::HLine);
    sep->setFrameShadow(QFrame::Plain);
    sep->setFixedHeight(1);
    return sep;
}

QLabel* OverlaySettingsPanel::makeSectionLabel(const QString& text)
{
    auto* lbl = new QLabel(text);
    lbl->setObjectName("sectionLabel");
    QFont f = lbl->font();
    f.setPointSize(8);
    f.setBold(true);
    lbl->setFont(f);
    return lbl;
}

QCheckBox* OverlaySettingsPanel::addCheck(QVBoxLayout* layout,
                                          const QString& label,
                                          bool& field)
{
    auto* cb = new QCheckBox(label, this);
    cb->setChecked(field);

    // Connect checkbox toggled → update the bool field → emit change signal
    connect(cb, &QCheckBox::toggled, this, [this, &field](bool checked) {
        field = checked;
        emit settingsChanged(m_settings);
    });

    layout->addWidget(cb);
    return cb;
}
