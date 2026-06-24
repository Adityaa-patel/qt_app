#include "DemoListWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QListWidgetItem>
#include <QIcon>
#include <QGroupBox>
#include <QScrollArea>
#include <QApplication>

DemoListWidget::DemoListWidget(QWidget *parent)
    : QWidget(parent),
      m_settings(new QSettings("CS2Demoo", "CS2Analytics", this))
{
    createUI();
    loadFolderPathFromSettings();
}

void DemoListWidget::createUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    // ===== Folder Selection Section =====
    QLabel *folderLabel = new QLabel("Demo Folder:");
    folderLabel->setStyleSheet("font-weight: bold; margin-bottom: 4px;");
    mainLayout->addWidget(folderLabel);

    QHBoxLayout *folderLayout = new QHBoxLayout();
    folderLayout->setSpacing(4);
    
    m_folderPathEdit = new QLineEdit();
    m_folderPathEdit->setPlaceholderText("Select folder containing demo files...");
    m_folderPathEdit->setReadOnly(false);
    connect(m_folderPathEdit, &QLineEdit::textChanged, 
            this, &DemoListWidget::onFolderPathChanged);
    folderLayout->addWidget(m_folderPathEdit);

    m_browseFolderBtn = new QPushButton();
    m_browseFolderBtn->setIcon(QApplication::style()->standardIcon(QStyle::SP_DialogOpenButton));
    m_browseFolderBtn->setMaximumWidth(40);
    m_browseFolderBtn->setToolTip("Browse for demo folder");
    connect(m_browseFolderBtn, &QPushButton::clicked, this, &DemoListWidget::onBrowseFolder);
    folderLayout->addWidget(m_browseFolderBtn);

    mainLayout->addLayout(folderLayout);

    // ===== Search Section =====
    QLabel *searchLabel = new QLabel("Search:");
    searchLabel->setStyleSheet("font-weight: bold; margin-top: 8px; margin-bottom: 4px;");
    mainLayout->addWidget(searchLabel);

    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText("Search demos by name...");
    connect(m_searchEdit, &QLineEdit::textChanged, 
            this, &DemoListWidget::onSearchTextChanged);
    mainLayout->addWidget(m_searchEdit);

    // ===== Filters Section =====
    QGroupBox *filterGroup = new QGroupBox("Filters");
    filterGroup->setStyleSheet("QGroupBox { font-weight: bold; } QGroupBox::title { margin-top: 6px; }");
    QVBoxLayout *filterLayout = new QVBoxLayout(filterGroup);
    filterLayout->setContentsMargins(8, 8, 8, 8);
    filterLayout->setSpacing(6);

    // File type filters
    QLabel *typeLabel = new QLabel("File Type:");
    typeLabel->setStyleSheet("margin-top: 4px;");
    filterLayout->addWidget(typeLabel);

    m_jsonFilesCheckbox = new QCheckBox("JSON Files (.json)");
    m_jsonFilesCheckbox->setChecked(true);
    connect(m_jsonFilesCheckbox, &QCheckBox::stateChanged, this, &DemoListWidget::onFilterChanged);
    filterLayout->addWidget(m_jsonFilesCheckbox);

    m_demFilesCheckbox = new QCheckBox("Demo Files (.dem)");
    m_demFilesCheckbox->setChecked(true);
    connect(m_demFilesCheckbox, &QCheckBox::stateChanged, this, &DemoListWidget::onFilterChanged);
    filterLayout->addWidget(m_demFilesCheckbox);

    // Sort options
    QLabel *sortLabel = new QLabel("Sort By:");
    sortLabel->setStyleSheet("margin-top: 8px;");
    filterLayout->addWidget(sortLabel);

    m_sortComboBox = new QComboBox();
    m_sortComboBox->addItem("Modified (Newest First)");
    m_sortComboBox->addItem("Modified (Oldest First)");
    m_sortComboBox->addItem("Name (A-Z)");
    m_sortComboBox->addItem("Name (Z-A)");
    m_sortComboBox->addItem("File Size (Largest)");
    m_sortComboBox->addItem("File Size (Smallest)");
    connect(m_sortComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), 
            this, &DemoListWidget::onFilterChanged);
    filterLayout->addWidget(m_sortComboBox);

    filterLayout->addStretch();
    mainLayout->addWidget(filterGroup);

    // ===== Demo List Section =====
    QLabel *listLabel = new QLabel("Available Demos:");
    listLabel->setStyleSheet("font-weight: bold; margin-top: 8px; margin-bottom: 4px;");
    mainLayout->addWidget(listLabel);

    m_demoListWidget = new QListWidget();
    m_demoListWidget->setAlternatingRowColors(true);
    m_demoListWidget->setStyleSheet(
        "QListWidget { border: 1px solid #cccccc; border-radius: 4px; }"
        "QListWidget::item:selected { background-color: #0078d7; color: white; }"
        "QListWidget::item:hover { background-color: #e8f4f8; }"
    );
    connect(m_demoListWidget, &QListWidget::itemClicked,
            this, &DemoListWidget::onListItemClicked);
    mainLayout->addWidget(m_demoListWidget, 1);

    mainLayout->addStretch(0);
}

void DemoListWidget::onBrowseFolder() {
    QString folderPath = QFileDialog::getExistingDirectory(this,
        tr("Select Demo Folder"), m_currentFolderPath,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    
    if (!folderPath.isEmpty()) {
        m_folderPathEdit->setText(folderPath);
    }
}

void DemoListWidget::onFolderPathChanged(const QString &path) {
    if (path != m_currentFolderPath) {
        m_currentFolderPath = path;
        saveFolderPathToSettings(path);
        scanDemoFolder();
        emit folderChanged(path);
    }
}

void DemoListWidget::scanDemoFolder() {
    m_allDemos = getAllDemoFilesInFolder(m_currentFolderPath);
    m_searchEdit->clear();
    applyFilters();
}

QStringList DemoListWidget::getAllDemoFilesInFolder(const QString &folderPath) {
    QStringList allDemos;
    
    if (!QDir(folderPath).exists()) {
        return allDemos;
    }

    QDir dir(folderPath);
    dir.setFilter(QDir::Files | QDir::Readable);
    dir.setNameFilters({"*.json", "*.dem"});
    dir.setSorting(QDir::Time | QDir::Reversed);

    for (const QString &fileName : dir.entryList()) {
        allDemos.append(dir.absoluteFilePath(fileName));
    }

    return allDemos;
}

void DemoListWidget::onSearchTextChanged(const QString &text) {
    applyFilters();
}

void DemoListWidget::onFilterChanged() {
    applyFilters();
}

void DemoListWidget::applyFilters() {
    m_filteredDemos.clear();
    QString searchText = m_searchEdit->text().toLower();

    for (const QString &demoPath : m_allDemos) {
        QFileInfo fileInfo(demoPath);
        QString fileName = fileInfo.fileName();
        QString suffix = fileInfo.suffix().toLower();

        // Apply file type filters
        bool typeMatch = false;
        if (suffix == "json" && m_jsonFilesCheckbox->isChecked()) {
            typeMatch = true;
        }
        if (suffix == "dem" && m_demFilesCheckbox->isChecked()) {
            typeMatch = true;
        }

        if (!typeMatch) continue;

        // Apply search filter
        if (!searchText.isEmpty() && !fileName.toLower().contains(searchText)) {
            continue;
        }

        m_filteredDemos.append(demoPath);
    }

    // Apply sorting
    int sortIndex = m_sortComboBox->currentIndex();
    if (sortIndex == 0) {
        // Modified (Newest First) - already sorted by default
    } else if (sortIndex == 1) {
        // Modified (Oldest First)
        std::reverse(m_filteredDemos.begin(), m_filteredDemos.end());
    } else if (sortIndex == 2) {
        // Name (A-Z)
        std::sort(m_filteredDemos.begin(), m_filteredDemos.end(),
                  [](const QString &a, const QString &b) {
                      return QFileInfo(a).fileName() < QFileInfo(b).fileName();
                  });
    } else if (sortIndex == 3) {
        // Name (Z-A)
        std::sort(m_filteredDemos.begin(), m_filteredDemos.end(),
                  [](const QString &a, const QString &b) {
                      return QFileInfo(a).fileName() > QFileInfo(b).fileName();
                  });
    } else if (sortIndex == 4) {
        // File Size (Largest)
        std::sort(m_filteredDemos.begin(), m_filteredDemos.end(),
                  [](const QString &a, const QString &b) {
                      return QFileInfo(a).size() > QFileInfo(b).size();
                  });
    } else if (sortIndex == 5) {
        // File Size (Smallest)
        std::sort(m_filteredDemos.begin(), m_filteredDemos.end(),
                  [](const QString &a, const QString &b) {
                      return QFileInfo(a).size() < QFileInfo(b).size();
                  });
    }

    populateDemoList(m_filteredDemos);
}

void DemoListWidget::populateDemoList(const QStringList &files) {
    m_demoListWidget->clear();

    for (const QString &filePath : files) {
        QFileInfo fileInfo(filePath);
        QString displayName = fileInfo.fileName();
        QString sizeStr = QString("%1 KB").arg(fileInfo.size() / 1024);
        QString displayText = QString("%1 (%2)").arg(displayName, sizeStr);

        QListWidgetItem *item = new QListWidgetItem(displayText);
        item->setData(Qt::UserRole, filePath);
        
        // Add icon based on file type
        if (fileInfo.suffix().toLower() == "json") {
            item->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogDetailedView));
        } else if (fileInfo.suffix().toLower() == "dem") {
            item->setIcon(QApplication::style()->standardIcon(QStyle::SP_FileDialogListView));
        }

        m_demoListWidget->addItem(item);
    }
}

void DemoListWidget::onListItemClicked(QListWidgetItem *item) {
    QString filePath = item->data(Qt::UserRole).toString();
    emit demoSelected(filePath);
}

QString DemoListWidget::getSelectedDemoPath() const {
    QListWidgetItem *currentItem = m_demoListWidget->currentItem();
    if (currentItem) {
        return currentItem->data(Qt::UserRole).toString();
    }
    return "";
}

QString DemoListWidget::getFolderPath() const {
    return m_currentFolderPath;
}

void DemoListWidget::loadFolderPathFromSettings() {
    QString savedPath = m_settings->value("demoFolderPath", "").toString();
    if (!savedPath.isEmpty() && QDir(savedPath).exists()) {
        m_folderPathEdit->setText(savedPath);
    }
}

void DemoListWidget::saveFolderPathToSettings(const QString &path) {
    m_settings->setValue("demoFolderPath", path);
    m_settings->sync();
}
