#ifndef PLAYLISTBUTTONWIDGET_H
#define PLAYLISTBUTTONWIDGET_H

#include <QWidget>
#include <QToolButton>
#include <QMenu>
#include <QString>
#include <QVector>
#include <QSet>
#include <optional>

// Data structures reflecting your TypeScript interfaces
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

    // Called by your manager when the active round changes
    void setSelectedRound(std::optional<RoundMetadata> round);
    
    // Called by your NetworkManager when playlist data finishes loading
    void setPlaylistsData(const QVector<StoredPlaylist>& playlists, bool hasPremium);
    
    // Sets the spinner state on the button
    void setUpdatingState(bool isUpdating);

signals:
    // Signals to hand off API work to your NetworkManager
    void loadPlaylistsRequested();
    void createPlaylistRequested(const QString& name, const QString& roundIdToAdd);
    void toggleRoundInPlaylistRequested(const QString& playlistId, const QString& roundId);
    
    // UI Navigation Signals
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