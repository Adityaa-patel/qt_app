#ifndef MATCHESFILTERWIDGET_H
#define MATCHESFILTERWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QListView>
#include <QSqlQueryModel>
#include <QPushButton>
#include <QProgressBar>
#include <QLabel>
#include <QGroupBox>

struct FilterCriteria {
    QStringList teams;
    QStringList coaches;
    QStringList players;
    QStringList igls;
    QStringList rawTerms;
};

class MatchesFilterWidget : public QWidget {
    Q_OBJECT

public:
    explicit MatchesFilterWidget(QWidget *parent = nullptr);
    ~MatchesFilterWidget() = default;

    void updateMatchQuery();
    void updateRoundQuery();
    void clearModels();
    int matchRowCount() const { return m_matchModel ? m_matchModel->rowCount() : -1; }

signals:
    void matchSelected(const QString &matchId);
    void roundSelected(const QString &matchId, int roundNum);
    void runAnalyticsRequested(const QString &matchId, const QVector<int> &rounds, const QString &side);

public slots:
    void onIndexerProgress(int percent);
    void onIndexerCompleted(int matchCount, int roundCount);

private slots:
    void onMatchSelected(const QModelIndex &index);
    void onRoundSelected(const QModelIndex &index);
    void onFilterChanged();
    void onRunAnalyticsClicked();

private:
    void createUI();
    void applyStyles();
    
    FilterCriteria parseSearchText(const QString &text);
    QString buildSqlFilter(const QString &box1, const QString &box2);
    QString buildBoxClause(const FilterCriteria &c, const QString &side);
    QString getSearchedTeamName();

    QLineEdit *m_searchEdit1;
    QLineEdit *m_searchEdit2;
    
    QCheckBox *m_ctCheckbox;
    QCheckBox *m_tCheckbox;
    QCheckBox *m_pistolCheckbox;

    QListView *m_matchListView;
    QListView *m_roundListView;

    QSqlQueryModel *m_matchModel;
    QSqlQueryModel *m_roundModel;

    QPushButton *m_analyticsBtn;
    QProgressBar *m_progressBar;
    QLabel *m_statusLabel;
};

#endif // MATCHESFILTERWIDGET_H
