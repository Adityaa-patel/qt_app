/*
 * OverlaySettings.h
 * ──────────────────
 * Plain-old-data struct that carries every per-overlay on/off flag,
 * plus a compact QWidget panel the user can open from the menu bar
 * to toggle individual layers in real time during a replay.
 *
 * The struct is intentionally kept tiny and copyable so it can be passed
 * by value to rendering functions without extra indirection.
 */

#ifndef OVERLAY_SETTINGS_H
#define OVERLAY_SETTINGS_H

#include <QWidget>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QFont>

// ─── Settings data ────────────────────────────────────────────────────────────

/**
 * OverlaySettings
 *
 * All fields default to 'on' so the experience is unchanged for existing
 * users who never open the panel.
 */
struct OverlaySettings {
    // ── Grenade / utility overlays ────────────────────────────────────────────
    bool showSmokes          = true;   ///< Smoke cloud circles
    bool showFires           = true;   ///< Molotov / incendiary inferno areas
    bool showFlashes         = true;   ///< Flashbang circles
    bool showNades           = true;   ///< HE grenade blast circles
    bool showTrajectories    = true;   ///< Grenade throw trajectory paths

    // ── Occlusion / visibility effects ───────────────────────────────────────
    bool showFlashOcclusion  = false;  ///< Visibility-polygon flash light cone (opt-in)
    bool showSmokeOcclusion  = false;  ///< Visibility-polygon smoke wall-clip (opt-in)

    // ── Player overlays ───────────────────────────────────────────────────────
    bool showAimLines        = true;   ///< Player view / aim direction lines
    bool showPlayerNames     = true;   ///< Name tags above player circles
    bool showHealthBars      = true;   ///< HP bar below player circles
    bool showWeaponLabels    = true;   ///< Active weapon name next to player

    // ── Map elements ──────────────────────────────────────────────────────────
    bool showBomb            = true;   ///< Bomb icon / planted indicator
    bool showHeatmap         = true;   ///< Position heatmap when in analyse mode
};

// ─── Settings panel widget ────────────────────────────────────────────────────

/**
 * OverlaySettingsPanel
 *
 * A lightweight floating widget (no parent = top-level window).
 * Emits settingsChanged() whenever any checkbox is toggled so connected
 * views can redraw immediately.
 *
 * Usage:
 *   auto* panel = new OverlaySettingsPanel();
 *   connect(panel, &OverlaySettingsPanel::settingsChanged,
 *           this, &MainWindow::onOverlaySettingsChanged);
 *   panel->show();
 */
class OverlaySettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit OverlaySettingsPanel(QWidget* parent = nullptr);

    /** Current settings snapshot — read this after each settingsChanged signal. */
    [[nodiscard]] const OverlaySettings& settings() const { return m_settings; }

signals:
    void settingsChanged(const OverlaySettings& settings);

private:
    OverlaySettings m_settings;

    // Helper: create one labeled section separator
    static QFrame* makeSeparator();
    static QLabel* makeSectionLabel(const QString& text);

    // Helper: create a checkbox and connect it to a bool field
    QCheckBox* addCheck(QVBoxLayout* layout,
                        const QString& label,
                        bool& field);
};

#endif // OVERLAY_SETTINGS_H
