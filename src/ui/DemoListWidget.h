#ifndef DEMOLISTWIDGET_H
#define DEMOLISTWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QSettings>
#include <QStringList>

class DemoListWidget : public QWidget {
    Q_OBJECT

public:
    explicit DemoListWidget(QWidget *parent = nullptr);
    ~DemoListWidget() = default;

    QString getSelectedDemoPath() const;
    QString getFolderPath() const;

signals:
    void demoSelected(const QString &filePath);
    void folderChanged(const QString &folderPath);

private slots:
    void onBrowseFolder();
    void onFolderPathChanged(const QString &path);
    void onSearchTextChanged(const QString &text);
    void onListItemClicked(QListWidgetItem *item);
    void onFilterChanged();
    void scanDemoFolder();
    void loadFolderPathFromSettings();
    void saveFolderPathToSettings(const QString &path);

private:
    void createUI();
    void populateDemoList(const QStringList &files);
    void applyFilters();
    QStringList getAllDemoFilesInFolder(const QString &folderPath);

    // UI Components
    QLineEdit *m_folderPathEdit;
    QPushButton *m_browseFolderBtn;
    QLineEdit *m_searchEdit;
    QListWidget *m_demoListWidget;
    
    // Filter components
    QCheckBox *m_jsonFilesCheckbox;
    QCheckBox *m_demFilesCheckbox;
    QComboBox *m_sortComboBox;
    
    // Data
    QString m_currentFolderPath;
    QStringList m_allDemos;
    QStringList m_filteredDemos;
    QSettings *m_settings;
};

#endif // DEMOLISTWIDGET_H
