#include "PlaylistButtonWidget.h"
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QAction>
#include <QIcon>

PlaylistButtonWidget::PlaylistButtonWidget(QWidget *parent) 
    : QWidget(parent), m_hasPremium(false), m_isUpdating(false) 
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    m_starButton = new QToolButton(this);
    m_starButton->setPopupMode(QToolButton::InstantPopup);
    m_starButton->setToolTip("Add to playlist");
    
    // Style the button to look like your outline-secondary React-Bootstrap button
    m_starButton->setStyleSheet(
        "QToolButton { border: 1px solid #6c757d; border-radius: 4px; background: transparent; padding: 4px; }"
        "QToolButton::menu-indicator { image: none; }" // Hides the little dropdown arrow
    );

    m_dropdownMenu = new QMenu(m_starButton);
    m_dropdownMenu->setStyleSheet("QMenu { background-color: #2b2b2b; color: white; border: 1px solid #444; }");
    m_starButton->setMenu(m_dropdownMenu);

    // Rebuild the menu dynamically right before it opens
    connect(m_dropdownMenu, &QMenu::aboutToShow, this, &PlaylistButtonWidget::onMenuAboutToShow);

    mainLayout->addWidget(m_starButton);
    updateButtonVisuals();
}

void PlaylistButtonWidget::setSelectedRound(std::optional<RoundMetadata> round) {
    m_selectedRound = round;
    updateButtonVisuals();
}

void PlaylistButtonWidget::setPlaylistsData(const QVector<StoredPlaylist>& playlists, bool hasPremium) {
    m_playlists = playlists;
    m_hasPremium = hasPremium;
    updateButtonVisuals();
}

void PlaylistButtonWidget::setUpdatingState(bool isUpdating) {
    m_isUpdating = isUpdating;
    updateButtonVisuals();
}

QString PlaylistButtonWidget::getRoundId(const RoundMetadata& round) const {
    return QString("%1.%2.%3").arg(round.matchId, round.mapName, QString::number(round.roundNum));
}

bool PlaylistButtonWidget::isRoundInAnyPlaylist() const {
    if (!m_selectedRound.has_value()) return false;
    
    QString currentRoundId = getRoundId(m_selectedRound.value());
    for (const auto& playlist : m_playlists) {
        if (playlist.items.contains(currentRoundId)) {
            return true;
        }
    }
    return false;
}

void PlaylistButtonWidget::updateButtonVisuals() {
    if (m_isUpdating) {
        // You would use a QMovie attached to a QLabel here if you wanted a true animated spinner,
        // but swapping the icon to a "sync" or "loading" icon works as a simple fallback.
        m_starButton->setIcon(QIcon(":/icons/spinner.png")); 
    } else {
        bool inPlaylist = isRoundInAnyPlaylist();
        // Emulating your bi-star-fill vs bi-star logic
        m_starButton->setIcon(QIcon(inPlaylist ? ":/icons/star_filled_yellow.png" : ":/icons/star_empty_gray.png"));
    }
}

void PlaylistButtonWidget::onMenuAboutToShow() {
    m_dropdownMenu->clear();

    if (!m_hasPremium) {
        // Close the menu immediately and show the upgrade modal
        m_dropdownMenu->hide();
        emit upgradeModalRequested();
        return;
    }

    if (!m_selectedRound.has_value()) {
        QAction *loadingAct = m_dropdownMenu->addAction("Loading...");
        loadingAct->setEnabled(false);
        emit loadPlaylistsRequested(); // Trigger the API fetch
        return;
    }

    QString currentRoundId = getRoundId(m_selectedRound.value());
    int userPlaylistCount = 0;

    // 1. Render User Playlists
    for (const auto& playlist : m_playlists) {
        if (!playlist.ownedByUser) continue;
        userPlaylistCount++;

        bool hasRound = playlist.items.contains(currentRoundId);
        QIcon starIcon(hasRound ? ":/icons/star_filled_yellow.png" : ":/icons/star_empty_gray.png");
        
        QAction *playAct = m_dropdownMenu->addAction(starIcon, playlist.name);
        connect(playAct, &QAction::triggered, this, [this, playlist, currentRoundId]() {
            emit toggleRoundInPlaylistRequested(playlist.playlistId, currentRoundId);
        });
    }

    if (userPlaylistCount > 0) m_dropdownMenu->addSeparator();

    // 2. Render "New Playlist" Option
    QAction *newPlayAct = m_dropdownMenu->addAction(QIcon(":/icons/plus_green.png"), "New Playlist");
    connect(newPlayAct, &QAction::triggered, this, &PlaylistButtonWidget::openNewPlaylistDialog);

    // 3. Render "All Playlists" Option
    if (userPlaylistCount > 0) {
        m_dropdownMenu->addSeparator();
        QAction *allPlayAct = m_dropdownMenu->addAction(QIcon(":/icons/list.png"), "All Playlists");
        connect(allPlayAct, &QAction::triggered, this, [this]() {
            emit navigateToAllPlaylistsRequested();
        });
    }
}

// --- The Modal Dialog Translation ---
void PlaylistButtonWidget::openNewPlaylistDialog() {
    // Replaces your <Modal> React-Bootstrap component
    QDialog dialog(this);
    dialog.setWindowTitle("Create Playlist");
    dialog.setStyleSheet("QDialog { background-color: #2b2b2b; color: white; }");
    dialog.setMinimumWidth(300);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);

    // Input Row
    QHBoxLayout *inputLayout = new QHBoxLayout();
    QLabel *nameLabel = new QLabel("Name", &dialog);
    nameLabel->setStyleSheet("font-weight: bold;");
    
    QLineEdit *nameInput = new QLineEdit(&dialog);
    nameInput->setPlaceholderText("New playlist name");
    nameInput->setStyleSheet("background-color: #1e1e1e; border: 1px solid #555; padding: 5px; color: white;");
    
    inputLayout->addWidget(nameLabel);
    inputLayout->addWidget(nameInput);
    layout->addLayout(inputLayout);

    // Buttons Row
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch(); // Push buttons to the right
    
    QPushButton *cancelBtn = new QPushButton("Cancel", &dialog);
    cancelBtn->setStyleSheet("background-color: transparent; border: 1px solid #6c757d; color: white; padding: 5px 15px;");
    connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);
    
    QPushButton *createBtn = new QPushButton("Create", &dialog);
    createBtn->setStyleSheet("background-color: #198754; color: white; border: none; border-radius: 3px; padding: 5px 15px;");
    createBtn->setEnabled(false); // Disabled until text is entered
    
    connect(nameInput, &QLineEdit::textChanged, createBtn, [createBtn](const QString &text) {
        createBtn->setEnabled(!text.trimmed().isEmpty());
    });

    connect(createBtn, &QPushButton::clicked, this, [this, &dialog, nameInput]() {
        QString playlistName = nameInput->text().trimmed();
        if (!playlistName.isEmpty()) {
            QString roundId = m_selectedRound.has_value() ? getRoundId(m_selectedRound.value()) : "";
            emit createPlaylistRequested(playlistName, roundId);
            dialog.accept();
        }
    });

    buttonLayout->addWidget(createBtn);
    buttonLayout->addWidget(cancelBtn);
    layout->addLayout(buttonLayout);

    // Show the modal blocking the main window
    dialog.exec(); 
}