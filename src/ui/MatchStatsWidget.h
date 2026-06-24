#ifndef MATCHSTATSWIDGET_H
#define MATCHSTATSWIDGET_H

#include <QWidget>
#include <QTableView>
#include <QSqlTableModel>
#include <QSqlQueryModel>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QLabel>

class MatchStatsWidget : public QWidget {
    Q_OBJECT

public:
    explicit MatchStatsWidget(QWidget *parent = nullptr);
    ~MatchStatsWidget() = default;

    void loadMatchStats(const QString& matchId);

private:
    void setupUi();
    void applyStyles();

    QTabWidget* m_tabWidget;
    QWidget* m_classicTab;
    QWidget* m_saberTab;

    QLabel* m_titleLabel;
    
    // Classic tab elements
    QLabel* m_teamALabel;
    QLabel* m_teamBLabel;
    QTableView* m_teamATable;
    QTableView* m_teamBTable;
    QSqlQueryModel* m_teamAModel;
    QSqlQueryModel* m_teamBModel;

    // Sabermetrics tab elements
    QLabel* m_saberTeamALabel;
    QLabel* m_saberTeamBLabel;
    QTableView* m_saberTeamATable;
    QTableView* m_saberTeamBTable;
    QSqlQueryModel* m_saberTeamAModel;
    QSqlQueryModel* m_saberTeamBModel;
};

#endif // MATCHSTATSWIDGET_H
