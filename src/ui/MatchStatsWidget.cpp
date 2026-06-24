#include "MatchStatsWidget.h"
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

MatchStatsWidget::MatchStatsWidget(QWidget *parent) : QWidget(parent) {
    setupUi();
    applyStyles();
}

void MatchStatsWidget::setupUi() {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(15);

    m_titleLabel = new QLabel("MATCH STATS", this);
    m_titleLabel->setObjectName("titleLabel");
    layout->addWidget(m_titleLabel);

    m_tabWidget = new QTabWidget(this);
    layout->addWidget(m_tabWidget, 1);

    // --- CLASSIC TAB ---
    m_classicTab = new QWidget(this);
    QVBoxLayout* classicLayout = new QVBoxLayout(m_classicTab);
    
    m_teamALabel = new QLabel("Team A", this);
    m_teamALabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #a0a0a5;");
    classicLayout->addWidget(m_teamALabel);

    m_teamATable = new QTableView(this);
    m_teamATable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_teamATable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_teamATable->horizontalHeader()->setStretchLastSection(true);
    m_teamATable->verticalHeader()->setVisible(false);
    m_teamATable->setShowGrid(false);
    classicLayout->addWidget(m_teamATable, 1);

    m_teamBLabel = new QLabel("Team B", this);
    m_teamBLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #a0a0a5; margin-top: 10px;");
    classicLayout->addWidget(m_teamBLabel);

    m_teamBTable = new QTableView(this);
    m_teamBTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_teamBTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_teamBTable->horizontalHeader()->setStretchLastSection(true);
    m_teamBTable->verticalHeader()->setVisible(false);
    m_teamBTable->setShowGrid(false);
    classicLayout->addWidget(m_teamBTable, 1);

    m_tabWidget->addTab(m_classicTab, "Classic HLTV");

    // --- SABERMETRICS TAB ---
    m_saberTab = new QWidget(this);
    QVBoxLayout* saberLayout = new QVBoxLayout(m_saberTab);
    
    m_saberTeamALabel = new QLabel("Team A", this);
    m_saberTeamALabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #a0a0a5;");
    saberLayout->addWidget(m_saberTeamALabel);

    m_saberTeamATable = new QTableView(this);
    m_saberTeamATable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_saberTeamATable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_saberTeamATable->horizontalHeader()->setStretchLastSection(true);
    m_saberTeamATable->verticalHeader()->setVisible(false);
    m_saberTeamATable->setShowGrid(false);
    saberLayout->addWidget(m_saberTeamATable, 1);

    m_saberTeamBLabel = new QLabel("Team B", this);
    m_saberTeamBLabel->setStyleSheet("font-size: 12px; font-weight: bold; color: #a0a0a5; margin-top: 10px;");
    saberLayout->addWidget(m_saberTeamBLabel);

    m_saberTeamBTable = new QTableView(this);
    m_saberTeamBTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_saberTeamBTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_saberTeamBTable->horizontalHeader()->setStretchLastSection(true);
    m_saberTeamBTable->verticalHeader()->setVisible(false);
    m_saberTeamBTable->setShowGrid(false);
    saberLayout->addWidget(m_saberTeamBTable, 1);

    m_tabWidget->addTab(m_saberTab, "Sabermetrics V1.0");

    m_teamAModel = new QSqlQueryModel(this);
    m_teamBModel = new QSqlQueryModel(this);
    m_saberTeamAModel = new QSqlQueryModel(this);
    m_saberTeamBModel = new QSqlQueryModel(this);
}

void MatchStatsWidget::applyStyles() {
    setStyleSheet(
        "MatchStatsWidget { background-color: #15151a; color: #ffffff; }"
        "QLabel#titleLabel { font-size: 14px; font-weight: bold; color: #0078d7; letter-spacing: 1px; }"
        "QTableView {"
        "  background-color: #1a1a21;"
        "  alternate-background-color: #212129;"
        "  color: #d1d1d6;"
        "  border: 1px solid #2d2d37;"
        "  border-radius: 4px;"
        "  font-family: 'Inter', sans-serif;"
        "  font-size: 11px;"
        "}"
        "QTableView::item { padding: 4px; }"
        "QTableView::item:selected { background-color: #2d3b5e; color: #ffffff; }"
        "QHeaderView::section {"
        "  background-color: #262631;"
        "  color: #a0a0a5;"
        "  padding: 4px;"
        "  border: none;"
        "  border-bottom: 1px solid #2d2d37;"
        "  font-weight: bold;"
        "  font-size: 10px;"
        "}"
        "QTabWidget::pane { border: 1px solid #2d2d37; border-radius: 4px; }"
        "QTabBar::tab { background: #262631; color: #a0a0a5; padding: 8px 16px; border-top-left-radius: 4px; border-top-right-radius: 4px; border: 1px solid #2d2d37; margin-right: 2px; }"
        "QTabBar::tab:selected { background: #0078d7; color: #ffffff; }"
    );
    
    m_teamATable->setAlternatingRowColors(true);
    m_teamBTable->setAlternatingRowColors(true);
    m_saberTeamATable->setAlternatingRowColors(true);
    m_saberTeamBTable->setAlternatingRowColors(true);
}

void MatchStatsWidget::loadMatchStats(const QString& matchId) {
    if (matchId.isEmpty()) return;

    // First, find the two teams for this match
    QSqlQuery q;
    q.prepare("SELECT team_a, team_b FROM matches WHERE match_id = :match_id");
    q.bindValue(":match_id", matchId);
    if (!q.exec() || !q.next()) return;

    QString teamA = q.value("team_a").toString();
    QString teamB = q.value("team_b").toString();

    m_titleLabel->setText(QString("MATCH STATS - %1 vs %2").arg(teamA, teamB));
    m_teamALabel->setText(teamA);
    m_teamBLabel->setText(teamB);
    m_saberTeamALabel->setText(teamA);
    m_saberTeamBLabel->setText(teamB);

    // Common query structure for HLTV style
    QString classicQuery = 
        "SELECT player_name AS 'Player', "
        "kills || '-' || deaths AS 'K-D', "
        "kills AS 'Kills', "
        "assists AS 'Assists', "
        "deaths AS 'Deaths', "
        "adr AS 'ADR', "
        "fk AS 'FK', "
        "hs AS 'HS' "
        "FROM player_match_stats "
        "WHERE match_id = '%1' AND team = '%2' "
        "ORDER BY kills DESC";

    m_teamAModel->setQuery(classicQuery.arg(matchId, teamA));
    m_teamATable->setModel(m_teamAModel);
    m_teamATable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); // Player name
    for(int i=1; i<8; ++i) m_teamATable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);

    m_teamBModel->setQuery(classicQuery.arg(matchId, teamB));
    m_teamBTable->setModel(m_teamBModel);
    m_teamBTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); // Player name
    for(int i=1; i<8; ++i) m_teamBTable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);

    // Sabermetrics Query
    QString saberQuery = 
        "SELECT player_name AS 'Player', "
        "eco_adj_kpts AS 'Eco K-Pts', "
        "round_swing_impact AS 'Swing Impact (ΔP)', "
        "survival_rating AS 'Survival', "
        "kast_pct || '%' AS 'KAST', "
        "rcs AS 'Consistency (RCS)' "
        "FROM player_match_stats "
        "WHERE match_id = '%1' AND team = '%2' "
        "ORDER BY round_swing_impact DESC";

    m_saberTeamAModel->setQuery(saberQuery.arg(matchId, teamA));
    m_saberTeamATable->setModel(m_saberTeamAModel);
    m_saberTeamATable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for(int i=1; i<6; ++i) m_saberTeamATable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);

    m_saberTeamBModel->setQuery(saberQuery.arg(matchId, teamB));
    m_saberTeamBTable->setModel(m_saberTeamBModel);
    m_saberTeamBTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for(int i=1; i<6; ++i) m_saberTeamBTable->horizontalHeader()->setSectionResizeMode(i, QHeaderView::ResizeToContents);
}
