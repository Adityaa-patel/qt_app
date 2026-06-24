#include "RecordingButtonWidget.h"
#include <QIcon>

RecordingButtonWidget::RecordingButtonWidget(QWidget *parent) 
    : QToolButton(parent), m_isPremium(false) 
{
    // Replaces the OverlayTrigger / Tooltip
    setToolTip("Record GIF");
    
    // Replaces the <i className="bi bi-image"></i>
    setIcon(QIcon(":/icons/image.png")); 
    
    // This allows the button to stay "pressed" (isActive)
    setCheckable(true); 

    // Replaces the React-Bootstrap 'outline-secondary' vs 'secondary' styling
    setStyleSheet(
        "QToolButton { "
        "  border: 1px solid #6c757d; "
        "  border-radius: 4px; "
        "  background: transparent; "
        "  padding: 5px; "
        "}"
        "QToolButton:hover { "
        "  background: #5c636a; "
        "}"
        "QToolButton:checked { "
        "  background: #6c757d; " // Solid background when active
        "}"
    );

    // Connect the click event to our custom handler
    connect(this, &QToolButton::clicked, this, &RecordingButtonWidget::onButtonClicked);
}

void RecordingButtonWidget::setActive(bool isActive) {
    // Programmatically update the visual state without emitting the clicked signal
    blockSignals(true);
    setChecked(isActive);
    blockSignals(false);
}

void RecordingButtonWidget::setPremiumStatus(bool isPremium) {
    m_isPremium = isPremium;
}

void RecordingButtonWidget::onButtonClicked(bool checked) {
    if (m_isPremium) {
        // User has premium, allow the toggle and notify the parent manager
        emit toggledState(checked);
    } else {
        // User is not premium! 
        // 1. Revert the visual toggle immediately
        blockSignals(true);
        setChecked(false);
        blockSignals(false);
        
        // 2. Request the upgrade modal
        emit upgradeModalRequested();
    }
}