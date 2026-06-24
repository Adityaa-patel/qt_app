#include "MatchesFilterWidget.h"
#include "DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QRegularExpression>
#include <QSqlError>
#include <QDebug>
#include <QSplitter>
#include <QCoreApplication>

MatchesFilterWidget::MatchesFilterWidget(QWidget *parent)
    : QWidget(parent)
{
    createUI();
    applyStyles();

    m_matchModel = new QSqlQueryModel(this);
    m_roundModel = new QSqlQueryModel(this);

    m_matchListView->setModel(m_matchModel);
    m_roundListView->setModel(m_roundModel);

    // Connect signals
    connect(m_searchEdit1, &QLineEdit::textChanged, this, &MatchesFilterWidget::onFilterChanged);
    connect(m_searchEdit2, &QLineEdit::textChanged, this, &MatchesFilterWidget::onFilterChanged);
    
    connect(m_ctCheckbox, &QCheckBox::checkStateChanged, this, &MatchesFilterWidget::onFilterChanged);
    connect(m_tCheckbox, &QCheckBox::checkStateChanged, this, &MatchesFilterWidget::onFilterChanged);
    connect(m_pistolCheckbox, &QCheckBox::checkStateChanged, this, &MatchesFilterWidget::onFilterChanged);

    connect(m_matchListView, &QListView::clicked, this, &MatchesFilterWidget::onMatchSelected);
    connect(m_roundListView, &QListView::clicked, this, &MatchesFilterWidget::onRoundSelected);
    connect(m_analyticsBtn, &QPushButton::clicked, this, &MatchesFilterWidget::onRunAnalyticsClicked);

    // Set initial state
    m_roundListView->setEnabled(false);
    m_analyticsBtn->setEnabled(false);
}

void MatchesFilterWidget::createUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    // 1. Header with Title and Rescan Button
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel("MATCH FILTERING SYSTEM", this);
    titleLabel->setObjectName("titleLabel");
    headerLayout->addWidget(titleLabel);
    
    headerLayout->addStretch();
    
    QPushButton *rescanBtn = new QPushButton("Rescan Demos", this);
    rescanBtn->setToolTip("Scan for newly extracted match data in the extracted_match_data folder");
    rescanBtn->setCursor(Qt::PointingHandCursor);
    // Use a lighter/different style for this utility button
    rescanBtn->setStyleSheet(
        "QPushButton { background: #2d2d37; border: 1px solid #3e3e4f; border-radius: 4px; color: #a0a0a5; padding: 4px 8px; font-size: 10px; font-weight: normal; }"
        "QPushButton:hover { background: #3e3e4f; color: white; }"
        "QPushButton:pressed { background: #1c1c24; }"
    );
    headerLayout->addWidget(rescanBtn);
    
    mainLayout->addLayout(headerLayout);
    
    connect(rescanBtn, &QPushButton::clicked, this, [this]() {
        m_statusLabel->setStyleSheet("color: #ffaa00; font-size: 11px;");
        
        // Pass a lambda to update the status label during extraction
        DatabaseManager::instance().runExtractionAndScan(
            "/home/useryay/Projects/scrap/src_code/src/qt_app/demos",
            "/home/useryay/Projects/scrap/src_code/src/qt_app/extracted_match_data",
            [this](const QString& status) {
                m_statusLabel->setText(status);
                QCoreApplication::processEvents();
            }
        );
        
        updateMatchQuery();
        m_statusLabel->setText("Database rescan complete");
        m_statusLabel->setStyleSheet("color: #00ff66; font-size: 11px;");
    });

    // 2. Search Box Inputs
    QVBoxLayout *searchLayout = new QVBoxLayout();
    searchLayout->setSpacing(6);

    m_searchEdit1 = new QLineEdit(this);
    m_searchEdit1->setPlaceholderText("Team/Coach/Player/IGL (e.g. team:Vitality)...");
    m_searchEdit1->setClearButtonEnabled(true);
    searchLayout->addWidget(m_searchEdit1);

    m_searchEdit2 = new QLineEdit(this);
    m_searchEdit2->setPlaceholderText("Versus Team/Coach/Player (e.g. team:MOUZ)...");
    m_searchEdit2->setClearButtonEnabled(true);
    searchLayout->addWidget(m_searchEdit2);

    mainLayout->addLayout(searchLayout);

    // 3. Round Checkboxes
    QGroupBox *roundGroup = new QGroupBox("Round Options", this);
    QHBoxLayout *checkLayout = new QHBoxLayout(roundGroup);
    checkLayout->setContentsMargins(8, 8, 8, 8);
    checkLayout->setSpacing(10);

    m_ctCheckbox = new QCheckBox("CT Side", roundGroup);
    m_tCheckbox = new QCheckBox("T Side", roundGroup);
    m_pistolCheckbox = new QCheckBox("Pistol", roundGroup);

    checkLayout->addWidget(m_ctCheckbox);
    checkLayout->addWidget(m_tCheckbox);
    checkLayout->addWidget(m_pistolCheckbox);

    mainLayout->addWidget(roundGroup);

    // 4. Splitter for Match List and Round List
    QSplitter *listSplitter = new QSplitter(Qt::Vertical, this);
    
    // Match List Container
    QWidget *matchContainer = new QWidget(listSplitter);
    QVBoxLayout *matchLayout = new QVBoxLayout(matchContainer);
    matchLayout->setContentsMargins(0, 0, 0, 0);
    matchLayout->setSpacing(4);
    QLabel *matchTitle = new QLabel("Available Matches", matchContainer);
    matchTitle->setStyleSheet("font-weight: bold; color: #a0a0a5; font-size: 11px; text-transform: uppercase;");
    m_matchListView = new QListView(matchContainer);
    m_matchListView->setAlternatingRowColors(true);
    matchLayout->addWidget(matchTitle);
    matchLayout->addWidget(m_matchListView);
    listSplitter->addWidget(matchContainer);

    // Round List Container
    QWidget *roundContainer = new QWidget(listSplitter);
    QVBoxLayout *roundLayout = new QVBoxLayout(roundContainer);
    roundLayout->setContentsMargins(0, 0, 0, 0);
    roundLayout->setSpacing(4);
    QLabel *roundTitle = new QLabel("Match Rounds", roundContainer);
    roundTitle->setStyleSheet("font-weight: bold; color: #a0a0a5; font-size: 11px; text-transform: uppercase;");
    m_roundListView = new QListView(roundContainer);
    m_roundListView->setAlternatingRowColors(true);
    roundLayout->addWidget(roundTitle);
    roundLayout->addWidget(m_roundListView);
    listSplitter->addWidget(roundContainer);

    listSplitter->setStretchFactor(0, 3);
    listSplitter->setStretchFactor(1, 2);
    mainLayout->addWidget(listSplitter, 1);

    // 5. Ingestion Progress & Analytics Button
    m_statusLabel = new QLabel("SQLite Database Ready", this);
    m_statusLabel->setStyleSheet("color: #00ff66; font-size: 11px;");
    mainLayout->addWidget(m_statusLabel);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setVisible(false);
    m_progressBar->setFixedHeight(8);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    mainLayout->addWidget(m_progressBar);

    m_analyticsBtn = new QPushButton("Run Deep Spatial Analytics", this);
    m_analyticsBtn->setFixedHeight(36);
    mainLayout->addWidget(m_analyticsBtn);
}

void MatchesFilterWidget::applyStyles() {
    setStyleSheet(
        "QWidget { background-color: #15151a; color: #ffffff; font-family: 'Inter', sans-serif; }"
        "QLabel#titleLabel { font-size: 13px; font-weight: bold; color: #0078d7; letter-spacing: 1px; }"
        "QLineEdit { background-color: #212129; color: #ffffff; border: 1px solid #2d2d37; border-radius: 6px; padding: 6px 10px; font-size: 12px; }"
        "QLineEdit:focus { border: 1px solid #0078d7; background-color: #262631; }"
        "QGroupBox { font-size: 11px; font-weight: bold; border: 1px solid #2d2d37; border-radius: 6px; margin-top: 10px; padding-top: 10px; color: #a0a0a5; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 8px; padding: 0 4px; }"
        "QCheckBox { font-size: 11px; color: #dddddf; }"
        "QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #2d2d37; border-radius: 3px; background: #212129; }"
        "QCheckBox::indicator:checked { background: #0078d7; border-color: #0078d7; }"
        "QListView { background-color: #1c1c24; border: 1px solid #2d2d37; border-radius: 6px; padding: 4px; color: #eeeeee; font-size: 12px; outline: none; }"
        "QListView::item { padding: 6px 8px; border-radius: 4px; margin-bottom: 2px; }"
        "QListView::item:hover { background-color: #262631; }"
        "QListView::item:selected { background-color: #0078d7; color: white; font-weight: bold; }"
        "QListView::item:selected:!active { background-color: #0078d7; color: white; }"
        "QListView::item:alternate { background-color: #181820; }"
        "QPushButton { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0078d7, stop:1 #005bb8); border: none; border-radius: 6px; color: white; font-weight: bold; font-size: 12px; }"
        "QPushButton:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0086ee, stop:1 #0066d0); }"
        "QPushButton:pressed { background-color: #004b93; }"
        "QPushButton:disabled { background: #2d2d37; color: #727278; }"
        "QProgressBar { background-color: #2d2d37; border-radius: 4px; }"
        "QProgressBar::chunk { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #00ff66, stop:1 #00bc4c); border-radius: 4px; }"
        "QScrollBar:vertical { border: none; background: #15151a; width: 8px; margin: 0px; }"
        "QScrollBar::handle:vertical { background: #3e3e4f; min-height: 20px; border-radius: 4px; }"
        "QScrollBar::handle:vertical:hover { background: #0078d7; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
    );
}

FilterCriteria MatchesFilterWidget::parseSearchText(const QString &text) {
    FilterCriteria criteria;
    QStringList parts = text.split(QRegularExpression("[\\s,]+"), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        if (part.startsWith("team:", Qt::CaseInsensitive)) {
            criteria.teams.append(part.mid(5).trimmed());
        } else if (part.startsWith("coach:", Qt::CaseInsensitive)) {
            criteria.coaches.append(part.mid(6).trimmed());
        } else if (part.startsWith("player:", Qt::CaseInsensitive)) {
            criteria.players.append(part.mid(7).trimmed());
        } else if (part.startsWith("igl:", Qt::CaseInsensitive)) {
            criteria.igls.append(part.mid(4).trimmed());
        } else {
            criteria.rawTerms.append(part.trimmed());
        }
    }
    return criteria;
}

QString MatchesFilterWidget::buildBoxClause(const FilterCriteria &c, const QString &side) {
    QStringList parts;
    QString teamCol = (side == "A") ? "team_a" : "team_b";
    QString coachCol = (side == "A") ? "coach_a" : "coach_b";
    QString iglCol = (side == "A") ? "igl_a" : "igl_b";
    QString playersCol = (side == "A") ? "team_a_players" : "team_b_players";

    for (const QString &t : c.teams) {
        parts.append(QString("%1 LIKE '%%2%'").arg(teamCol, t));
    }
    for (const QString &ch : c.coaches) {
        parts.append(QString("%1 LIKE '%%2%'").arg(coachCol, ch));
    }
    for (const QString &igl : c.igls) {
        parts.append(QString("%1 LIKE '%%2%'").arg(iglCol, igl));
    }
    for (const QString &p : c.players) {
        parts.append(QString("%1 LIKE '%%2%'").arg(playersCol, p));
    }
    for (const QString &term : c.rawTerms) {
        parts.append(QString("(%1 LIKE '%%5%' OR %2 LIKE '%%5%' OR %3 LIKE '%%5%' OR %4 LIKE '%%5%')")
                     .arg(teamCol, coachCol, iglCol, playersCol, term));
    }

    if (parts.isEmpty()) return "";
    return "(" + parts.join(" AND ") + ")";
}

QString MatchesFilterWidget::buildSqlFilter(const QString &box1, const QString &box2) {
    FilterCriteria c1 = parseSearchText(box1);
    FilterCriteria c2 = parseSearchText(box2);

    QStringList allTeams;
    allTeams.append(c1.teams);
    allTeams.append(c2.teams);

    QString whereClause;

    if (allTeams.size() >= 2) {
        // Multi-team search
        QString t1 = allTeams[0];
        QString t2 = allTeams[1];
        whereClause = QString("(((team_a LIKE '%%1%' AND team_b LIKE '%%2%') OR (team_a LIKE '%%2%' AND team_b LIKE '%%1%')))")
                      .arg(t1, t2);

        QStringList extraClauses;
        auto addExtras = [&](const FilterCriteria &c) {
            for (const QString &ch : c.coaches) extraClauses.append(QString("(coach_a LIKE '%%1%' OR coach_b LIKE '%%1%')").arg(ch));
            for (const QString &igl : c.igls) extraClauses.append(QString("(igl_a LIKE '%%1%' OR igl_b LIKE '%%1%')").arg(igl));
            for (const QString &p : c.players) extraClauses.append(QString("(team_a_players LIKE '%%1%' OR team_b_players LIKE '%%1%')").arg(p));
            for (const QString &term : c.rawTerms) {
                extraClauses.append(QString("(coach_a LIKE '%%1%' OR coach_b LIKE '%%1%' OR igl_a LIKE '%%1%' OR igl_b LIKE '%%1%' OR team_a_players LIKE '%%1%' OR team_b_players LIKE '%%1%')").arg(term));
            }
        };
        addExtras(c1);
        addExtras(c2);
        if (!extraClauses.isEmpty()) {
            whereClause += " AND " + extraClauses.join(" AND ");
        }
    } else {
        // Regular search
        QString clause1_A = buildBoxClause(c1, "A");
        QString clause1_B = buildBoxClause(c1, "B");
        QString clause2_A = buildBoxClause(c2, "A");
        QString clause2_B = buildBoxClause(c2, "B");

        if (!clause1_A.isEmpty() && !clause2_A.isEmpty()) {
            whereClause = QString("((%1 AND %2) OR (%3 AND %4))")
                          .arg(clause1_A, clause2_B, clause1_B, clause2_A);
        } else if (!clause1_A.isEmpty()) {
            whereClause = QString("(%1 OR %2)").arg(clause1_A, clause1_B);
        } else if (!clause2_A.isEmpty()) {
            whereClause = QString("(%1 OR %2)").arg(clause2_A, clause2_B);
        }
    }

    return whereClause;
}

QString MatchesFilterWidget::getSearchedTeamName() {
    QString box1Text = m_searchEdit1->text().trimmed();
    QString box2Text = m_searchEdit2->text().trimmed();

    auto extractTeam = [](const QString &text) -> QString {
        QStringList parts = text.split(QRegularExpression("[\\s,]+"), Qt::SkipEmptyParts);
        for (const QString &part : parts) {
            if (part.startsWith("team:", Qt::CaseInsensitive)) {
                return part.mid(5).trimmed();
            }
        }
        // If no team: prefix is found, check if it matches team names
        for (const QString &part : parts) {
            if (!part.contains(":")) {
                return part; // Return first raw search term
            }
        }
        return "";
    };

    QString t1 = extractTeam(box1Text);
    if (!t1.isEmpty()) return t1;
    return extractTeam(box2Text);
}

void MatchesFilterWidget::updateMatchQuery() {
    QString box1Text = m_searchEdit1->text().trimmed();
    QString box2Text = m_searchEdit2->text().trimmed();

    // The display_name will be column 0, and match_id will be column 1.
    // We display column 0 in QListView, and use column 1 for internal operations.
    QString queryStr = 
        "SELECT "
        "  team_a || ' (' || team_a_score || ') vs (' || team_b_score || ') ' || team_b || ' [' || map_name || ']' AS display_name, "
        "  match_id "
        "FROM matches";

    QString whereClause = buildSqlFilter(box1Text, box2Text);
    if (!whereClause.isEmpty()) {
        queryStr += " WHERE " + whereClause;
    }

    m_matchModel->setQuery(queryStr, DatabaseManager::instance().database());
    if (m_matchModel->lastError().isValid()) {
        qDebug() << "Match query error:" << m_matchModel->lastError().text();
    }
}

void MatchesFilterWidget::updateRoundQuery() {
    QModelIndex currentIndex = m_matchListView->currentIndex();
    if (!currentIndex.isValid()) {
        m_roundModel->clear();
        m_roundListView->setEnabled(false);
        m_analyticsBtn->setEnabled(false);
        return;
    }

    QString matchId = m_matchModel->index(currentIndex.row(), 1).data().toString();
    QString searchedTeam = getSearchedTeamName();

    QString queryStr = 
        "SELECT "
        "  'Round ' || round_num || ': ' || winning_team || ' won (' || winning_side || ' - ' || round_end_reason || ')' AS display_name, "
        "  round_num, "
        "  match_id "
        "FROM rounds "
        "WHERE match_id = '" + matchId + "'";

    QStringList conditions;
    if (m_pistolCheckbox->isChecked()) {
        conditions.append("is_pistol = 1");
    }

    if (!searchedTeam.isEmpty()) {
        if (m_ctCheckbox->isChecked() && !m_tCheckbox->isChecked()) {
            conditions.append(QString("(ct_team LIKE '%%1%' OR (t_team NOT LIKE '%%1%' AND ct_team LIKE '%%1%'))").arg(searchedTeam));
        } else if (m_tCheckbox->isChecked() && !m_ctCheckbox->isChecked()) {
            conditions.append(QString("(t_team LIKE '%%1%' OR (ct_team NOT LIKE '%%1%' AND t_team LIKE '%%1%'))").arg(searchedTeam));
        }
    } else {
        if (m_ctCheckbox->isChecked() && !m_tCheckbox->isChecked()) {
            conditions.append("winning_side = 'CT'");
        } else if (m_tCheckbox->isChecked() && !m_ctCheckbox->isChecked()) {
            conditions.append("winning_side = 'T'");
        }
    }

    if (!conditions.isEmpty()) {
        queryStr += " AND " + conditions.join(" AND ");
    }

    queryStr += " ORDER BY round_num ASC";

    m_roundModel->setQuery(queryStr, DatabaseManager::instance().database());
    m_roundListView->setEnabled(true);
    m_analyticsBtn->setEnabled(true);
}

void MatchesFilterWidget::onMatchSelected(const QModelIndex &index) {
    if (!index.isValid()) return;

    QString matchId = m_matchModel->index(index.row(), 1).data().toString();
    emit matchSelected(matchId);
    
    updateRoundQuery();
}

void MatchesFilterWidget::onRoundSelected(const QModelIndex &index) {
    if (!index.isValid()) return;

    int roundNum = m_roundModel->index(index.row(), 1).data().toInt();
    QString matchId = m_roundModel->index(index.row(), 2).data().toString();
    
    emit roundSelected(matchId, roundNum);
}

void MatchesFilterWidget::onFilterChanged() {
    // If the sender is one of the search boxes, update matches.
    if (sender() == m_searchEdit1 || sender() == m_searchEdit2) {
        updateMatchQuery();
    }
    // Update rounds because filters or match selection changed.
    updateRoundQuery();
}

void MatchesFilterWidget::onRunAnalyticsClicked() {
    QModelIndex matchIndex = m_matchListView->currentIndex();
    if (!matchIndex.isValid()) return;

    QString matchId = m_matchModel->index(matchIndex.row(), 1).data().toString();

    // Gather rounds currently visible in the rounds model
    QVector<int> rounds;
    QModelIndexList selectedRounds = m_roundListView->selectionModel()->selectedRows();
    
    if (!selectedRounds.isEmpty()) {
        for (const QModelIndex &idx : selectedRounds) {
            rounds.append(m_roundModel->index(idx.row(), 1).data().toInt());
        }
    } else {
        int rowCount = m_roundModel->rowCount();
        for (int i = 0; i < rowCount; ++i) {
            rounds.append(m_roundModel->index(i, 1).data().toInt());
        }
    }

    // Determine target side filter
    QString side = "";
    if (m_ctCheckbox->isChecked() && !m_tCheckbox->isChecked()) side = "CT";
    else if (m_tCheckbox->isChecked() && !m_ctCheckbox->isChecked()) side = "T";

    emit runAnalyticsRequested(matchId, rounds, side);
}

void MatchesFilterWidget::onIndexerProgress(int percent) {
    m_progressBar->setVisible(true);
    m_progressBar->setValue(percent);
    m_statusLabel->setText(QString("Ingesting Demo Files: %1%").arg(percent));
    m_statusLabel->setStyleSheet("color: #0078d7; font-size: 11px;");
}

void MatchesFilterWidget::onIndexerCompleted(int matchCount, int roundCount) {
    m_progressBar->setVisible(false);
    m_statusLabel->setText(QString("Indexed: %1 Matches, %2 Rounds").arg(matchCount).arg(roundCount));
    m_statusLabel->setStyleSheet("color: #00ff66; font-size: 11px;");
    
    // Refresh UI
    updateMatchQuery();
}
