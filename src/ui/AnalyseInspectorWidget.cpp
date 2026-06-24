#include "AnalyseInspectorWidget.h"
#include <QDebug>

AnalyseInspectorWidget::AnalyseInspectorWidget(QWidget *parent) : QWidget(parent) {
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(10);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);

    // 1. Progress Bar Section
    m_progressLabel = new QLabel("Loading rounds...", this);
    m_progressLabel->setStyleSheet("color: #666666; font-size: 12px;");
    m_mainLayout->addWidget(m_progressLabel);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setFixedHeight(15);
    m_mainLayout->addWidget(m_progressBar);

    // 2. Analysis Type Segmented Control (Default / Heatmap / Grenades)
    m_analysisTypeGroup = new QButtonGroup(this);
    m_analysisTypeGroup->setExclusive(true); // Single select
    QMap<QString, QString> analysisOptions = {
        {"replay", "Default"}, {"heatmap", "Heatmap"}, {"grenades", "Grenades"}
    };
    m_mainLayout->addWidget(createSegmentedControl(analysisOptions, m_analysisTypeGroup));
    
    // Connect the group to emit our signal and toggle specific UI parts
    connect(m_analysisTypeGroup, &QButtonGroup::idToggled, this, &AnalyseInspectorWidget::onAnalysisTypeToggled);

    // 3. Sides Control (T / CT)
    m_sideGroup = new QButtonGroup(this);
    m_sideGroup->setExclusive(false); // Multi-select (allow both T and CT)
    QMap<QString, QString> sideOptions = {{"T", "T"}, {"CT", "CT"}};
    m_mainLayout->addWidget(createSegmentedControl(sideOptions, m_sideGroup, true));

    // 4. Heatmap Smoothing Slider (Hidden by default)
    m_heatmapControlsWidget = new QWidget(this);
    QHBoxLayout *heatmapLayout = new QHBoxLayout(m_heatmapControlsWidget);
    heatmapLayout->addWidget(new QLabel("Smoothing", this));
    
    m_heatmapSlider = new QSlider(Qt::Horizontal, this);
    m_heatmapSlider->setRange(33, 150); // Represents 0.33 to 1.50
    m_heatmapSlider->setValue(100); // Default 1.0
    connect(m_heatmapSlider, &QSlider::valueChanged, this, [this](int val){
        emit heatmapSmoothingChanged(val / 100.0);
    });
    heatmapLayout->addWidget(m_heatmapSlider);
    
    m_heatmapControlsWidget->setVisible(false);
    m_mainLayout->addWidget(m_heatmapControlsWidget);

    // Add a stretch so everything aligns to the top
    m_mainLayout->addStretch();

    // 5. Footer (Matches Button & Round Count)
    QHBoxLayout *footerLayout = new QHBoxLayout();
    m_matchesButton = new QPushButton(QIcon(":/icons/search.png"), " Matches", this);
    connect(m_matchesButton, &QPushButton::clicked, this, &AnalyseInspectorWidget::matchesButtonClicked);
    
    m_roundCountLabel = new QLabel("0 rounds", this);
    m_roundCountLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    
    footerLayout->addWidget(m_matchesButton);
    footerLayout->addStretch();
    footerLayout->addWidget(m_roundCountLabel);
    m_mainLayout->addLayout(footerLayout);
}

// Reusable helper to create the button groups (Replaces your React MultiSelectButtonGroup)
QWidget* AnalyseInspectorWidget::createSegmentedControl(const QMap<QString, QString>& options, QButtonGroup* outGroup, bool multiSelect) {
    QWidget *container = new QWidget(this);
    QHBoxLayout *layout = new QHBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0); // Buttons touch each other

    int id = 0;
    for (auto it = options.begin(); it != options.end(); ++it) {
        QPushButton *btn = new QPushButton(it.value(), container);
        btn->setCheckable(true);
        btn->setProperty("optionKey", it.key()); // Store the original key
        
        // CSS to make them look like segmented controls
        btn->setStyleSheet(
            "QPushButton { background-color: #333; color: #CCC; border: 1px solid #444; padding: 5px; }"
            "QPushButton:checked { background-color: #007BFF; color: white; border: 1px solid #0056b3; }"
        );

        outGroup->addButton(btn, id++);
        layout->addWidget(btn);
    }
    
    outGroup->setExclusive(!multiSelect);
    return container;
}

void AnalyseInspectorWidget::onAnalysisTypeToggled(int id, bool checked) {
    if (!checked) return; // Ignore un-checks in exclusive groups
    
    QAbstractButton *btn = m_analysisTypeGroup->button(id);
    QString type = btn->property("optionKey").toString();
    
    // Conditionally show/hide UI elements
    m_heatmapControlsWidget->setVisible(type == "heatmap");
    
    emit analysisTypeChanged(type);
}

void AnalyseInspectorWidget::setProgress(double progress, int currentRounds, int totalRounds) {
    m_progressBar->setValue(progress * 100);
    
    if (progress >= 1.0) {
        m_progressLabel->setText(QString("Done (%1/%2)").arg(currentRounds).arg(totalRounds));
    } else {
        m_progressLabel->setText(QString("Loading rounds (%1/%2)...").arg(currentRounds).arg(totalRounds));
    }
}

void AnalyseInspectorWidget::setFilteredRoundCount(int count) {
    m_roundCountLabel->setText(QString("%1 rounds").arg(count));
    m_roundCountLabel->setStyleSheet(count == 0 ? "color: #ff4444;" : "color: #bbbbbb;");
}