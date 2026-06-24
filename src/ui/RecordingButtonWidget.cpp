#include "RecordingButtonWidget.h"
#include <QIcon>

RecordingButtonWidget::RecordingButtonWidget(QWidget *parent) 
    : QToolButton(parent), m_isPremium(false) 
{
    setToolTip("Record GIF");
    
    setIcon(QIcon(":/icons/image.png")); 
    
    setCheckable(true); 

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

    connect(this, &QToolButton::clicked, this, &RecordingButtonWidget::onButtonClicked);
}

void RecordingButtonWidget::setActive(bool isActive) {
    blockSignals(true);
    setChecked(isActive);
    blockSignals(false);
}

void RecordingButtonWidget::setPremiumStatus(bool isPremium) {
    m_isPremium = isPremium;
}

void RecordingButtonWidget::onButtonClicked(bool checked) {
    if (m_isPremium) {
        emit toggledState(checked);
    } else {
        blockSignals(true);
        setChecked(false);
        blockSignals(false);
        
        emit upgradeModalRequested();
    }
}