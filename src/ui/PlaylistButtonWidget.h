#ifndef PLAYLISTBUTTONWIDGET_H
#define PLAYLISTBUTTONWIDGET_H

#include <QWidget>
#include <QToolButton>
#include <QMenu>
#include <QString>
#include <QVector>
#include <QSet>
#include <optional>

struct RoundMetadata {
    QString matchId;
    QString mapName;
    int roundNum;
};

struct StoredPlaylist {
    QString playlistId;
    QString name;
    QSet<QString> items; // Set of round IDs
    bool ownedByUser;
};

class PlaylistButtonWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlaylistButtonWidget(QWidget *parent = nullptr);
    ~PlaylistButtonWidget() = default;

    void setSelectedRound(std::optional<RoundMetadata> round);
    
    void setPlaylistsData(const QVector<StoredPlaylist>& playlists, bool hasPremium);
    
    void setUpdatingState(bool isUpdating);

signals:
    void loadPlaylistsRequested();
    void createPlaylistRequested(const QString& name, const QString& roundIdToAdd);
    void toggleRoundInPlaylistRequested(const QString& playlistId, const QString& roundId);
    
    void upgradeModalRequested();
    void navigateToAllPlaylistsRequested();

private slots:
    void onMenuAboutToShow();
    void openNewPlaylistDialog();

private:
    void updateButtonVisuals();
    bool isRoundInAnyPlaylist() const;
    QString getRoundId(const RoundMetadata& round) const;

    QToolButton *m_starButton;
    QMenu *m_dropdownMenu;
    
    std::optional<RoundMetadata> m_selectedRound;
    QVector<StoredPlaylist> m_playlists;
    
    bool m_hasPremium;
    bool m_isUpdating;
};

#endif // PLAYLISTBUTTONWIDGET_H