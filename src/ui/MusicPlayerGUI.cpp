#include "MusicPlayerGUI.h"
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QMimeData>
#include <QSet>

MusicPlayerGUI::MusicPlayerGUI(QWidget* parent) : QWidget(parent) {
    setWindowTitle("Music Player — DSA Edition");
    resize(1040, 640);
    setMinimumSize(720, 480);
    setAcceptDrops(true);

    isMuted = false;
    previousVolume = 100;
    rateIndex = 1; // 1.0x

    // --- 1. PORTABLE ASSET & STORAGE PATHS ---
    iconPath = resolveAssetDir("assets/icons/controls");
    if (!QDir(iconPath).exists()) iconPath = resolveAssetDir("MediaControl");
    appPath = resolveAssetDir("assets/icons/app");
    if (!QDir(appPath).exists()) appPath = resolveAssetDir("MediaPlayer");
    ctrl.initializeStorage(resolvePlaylistFilePath().toStdString());

    // --- 2. WINDOW ICON ---
    setWindowIcon(QIcon(appPath + "Music_Icon.svg"));

    // --- 3. DARK MODE STYLE SHEET ---
    QString cssTemplate = R"(
        QWidget {
            background-color: #050510;
            color: #ffffff;
            font-family: 'Segoe UI', 'Inter', sans-serif;
            font-size: 14px;
        }

        QWidget#TopBar {
            background-color: #0b0b18;
            border-bottom: 1px solid #1a1a2e;
        }

        QLabel#TrackTitle {
            color: #ffffff;
            font-size: 15px;
            font-weight: bold;
        }

        QLabel#TrackSubtitle {
            color: #9aa0b4;
            font-size: 12px;
            font-weight: normal;
        }

        QLabel#TrackBadge {
            background-color: #141428;
            color: #4caf50;
            border: 1px solid #262642;
            border-radius: 10px;
            padding: 3px 10px;
            font-size: 12px;
            font-weight: 600;
        }

        QLineEdit#SearchInput {
            background-color: #111124;
            color: #ffffff;
            border: 1px solid #262642;
            border-radius: 16px;
            padding: 6px 14px;
            font-size: 13px;
        }
        QLineEdit#SearchInput:focus {
            border: 1px solid #4caf50;
        }

        QListWidget {
            background-color: #050510;
            border: none;
            outline: none;
            padding: 12px 16px;
            font-size: 15px;
        }
        QListWidget::item {
            padding: 10px 12px;
            border-bottom: 1px solid #141428;
            border-radius: 4px;
            color: #b8bccf;
        }
        QListWidget::item:hover {
            background-color: #101024;
            color: #ffffff;
        }
        QListWidget::item:selected {
            background-color: #1a1a2e;
            color: #4caf50;
            border-left: 4px solid #4caf50;
        }

        QWidget#SidePanel {
            background-color: #080814;
            border-left: 1px solid #1a1a2e;
        }
        QLabel#SectionHeader {
            color: #4caf50;
            font-size: 12px;
            font-weight: bold;
            letter-spacing: 0.6px;
        }
        QListWidget#SideList {
            background-color: #080814;
            padding: 4px 8px;
            font-size: 13px;
        }
        QListWidget#SideList::item {
            padding: 6px 8px;
            border-bottom: 1px solid #131326;
        }

        QPushButton#SmallActionBtn {
            background-color: #141428;
            color: #cccccc;
            border: 1px solid #262642;
            border-radius: 10px;
            padding: 2px 10px;
            min-width: 44px;
            min-height: 22px;
            font-size: 11px;
            background-image: none;
        }
        QPushButton#SmallActionBtn:hover {
            border-color: #4caf50;
            color: #4caf50;
        }

        QWidget#BottomBar {
            background-color: #0b0b18;
            border-top: 1px solid #222238;
        }

        QSlider::groove:horizontal {
            border: none;
            height: 6px;
            background: #2b2b40;
            margin: 2px 0;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #ffffff;
            border: none;
            width: 12px;
            height: 12px;
            margin: -3px 0;
            border-radius: 6px;
        }
        QSlider::sub-page:horizontal {
            background: #4caf50;
            border-radius: 3px;
        }

        QPushButton {
            background-color: transparent;
            background-image: url(%1Shadow.png);
            background-repeat: no-repeat;
            background-position: center;
            border: none;
            min-width: 38px;
            min-height: 38px;
            border-radius: 19px;
            color: #dddddd;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: rgba(255, 255, 255, 0.08);
        }
        QPushButton:pressed {
            background-color: rgba(255, 255, 255, 0.14);
        }
        QPushButton[active="true"] {
            background-color: rgba(76, 175, 80, 0.18);
            color: #4caf50;
        }

        QLabel {
            background: transparent;
            color: #eeeeee;
            font-weight: bold;
        }

        QMessageBox {
            background-color: #0b0b18;
        }
        QMessageBox QPushButton {
            background-image: none;
            background-color: #141428;
            color: #ffffff;
            border: 1px solid #4caf50;
            border-radius: 6px;
            padding: 5px 16px;
            min-width: 72px;
            min-height: 26px;
        }
        QMessageBox QPushButton:hover {
            background-color: #1a2e1f;
        }

        QMenu {
            background-color: #0e0e20;
            color: #ffffff;
            border: 1px solid #262642;
            padding: 4px;
        }
        QMenu::item {
            padding: 6px 18px;
            border-radius: 4px;
        }
        QMenu::item:selected {
            background-color: #1a1a2e;
            color: #4caf50;
        }
    )";
    setStyleSheet(cssTemplate.arg(appPath));

    // --- 4. MAIN LAYOUT ---
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Top Now-Playing & Search Bar
    QWidget* topBar = new QWidget(this);
    topBar->setObjectName("TopBar");
    topBar->setFixedHeight(78);

    QHBoxLayout* topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(18, 10, 18, 10);
    topLayout->setSpacing(14);

    coverArtLabel = new QLabel(this);
    coverArtLabel->setFixedSize(54, 54);
    coverArtLabel->setScaledContents(true);
    coverArtLabel->setPixmap(QPixmap(appPath + "Default_CoverArt.svg"));

    QVBoxLayout* trackInfoLayout = new QVBoxLayout();
    trackInfoLayout->setSpacing(2);
    nowPlayingTitle = new QLabel("No Track Loaded", this);
    nowPlayingTitle->setObjectName("TrackTitle");
    nowPlayingSubtitle = new QLabel("Double-click a song or click + to add music", this);
    nowPlayingSubtitle->setObjectName("TrackSubtitle");
    trackInfoLayout->addWidget(nowPlayingTitle);
    trackInfoLayout->addWidget(nowPlayingSubtitle);

    searchInput = new QLineEdit(this);
    searchInput->setObjectName("SearchInput");
    searchInput->setPlaceholderText("Search title or artist...");
    searchInput->setClearButtonEnabled(true);
    searchInput->setFocusPolicy(Qt::ClickFocus);
    searchInput->setFixedWidth(220);

    trackCountLabel = new QLabel("0 tracks", this);
    trackCountLabel->setObjectName("TrackBadge");

    topLayout->addWidget(coverArtLabel);
    topLayout->addLayout(trackInfoLayout, 1);
    topLayout->addWidget(searchInput);
    topLayout->addWidget(trackCountLabel);
    mainLayout->addWidget(topBar);

    // Center Split: Playlist + Queue/History Side Panel
    QHBoxLayout* contentLayout = new QHBoxLayout();
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);

    playlistView = new QListWidget(this);
    playlistView->setFocusPolicy(Qt::StrongFocus);
    playlistView->setContextMenuPolicy(Qt::CustomContextMenu);
    contentLayout->addWidget(playlistView, 1);

    sidePanel = new QWidget(this);
    sidePanel->setObjectName("SidePanel");
    sidePanel->setFixedWidth(250);
    QVBoxLayout* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(12, 12, 12, 12);
    sideLayout->setSpacing(8);

    QHBoxLayout* queueHeaderLayout = new QHBoxLayout();
    QLabel* queueHeader = new QLabel("UP NEXT (QUEUE • FIFO)", sidePanel);
    queueHeader->setObjectName("SectionHeader");
    clearQueueBtn = new QPushButton("Clear", sidePanel);
    clearQueueBtn->setObjectName("SmallActionBtn");
    queueHeaderLayout->addWidget(queueHeader);
    queueHeaderLayout->addStretch();
    queueHeaderLayout->addWidget(clearQueueBtn);

    queueView = new QListWidget(sidePanel);
    queueView->setObjectName("SideList");
    queueView->setFocusPolicy(Qt::NoFocus);

    QLabel* historyHeader = new QLabel("HISTORY (STACK • LIFO)", sidePanel);
    historyHeader->setObjectName("SectionHeader");

    historyView = new QListWidget(sidePanel);
    historyView->setObjectName("SideList");
    historyView->setFocusPolicy(Qt::NoFocus);

    sideLayout->addLayout(queueHeaderLayout);
    sideLayout->addWidget(queueView, 1);
    sideLayout->addWidget(historyHeader);
    sideLayout->addWidget(historyView, 1);

    contentLayout->addWidget(sidePanel);
    mainLayout->addLayout(contentLayout, 1);

    // Bottom Bar
    QWidget* bottomBar = new QWidget(this);
    bottomBar->setObjectName("BottomBar");
    bottomBar->setFixedHeight(106);

    QVBoxLayout* bottomLayout = new QVBoxLayout(bottomBar);
    bottomLayout->setContentsMargins(20, 10, 20, 10);
    bottomLayout->setSpacing(8);

    // Row 1: Progress
    QHBoxLayout* progressLayout = new QHBoxLayout();
    currentTimeLabel = new QLabel("00:00", this);
    currentTimeLabel->setFixedWidth(48);
    totalTimeLabel = new QLabel("00:00", this);
    totalTimeLabel->setFixedWidth(48);
    totalTimeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    progressSlider = new ClickableSlider(Qt::Horizontal, this);
    progressSlider->setCursor(Qt::PointingHandCursor);

    progressLayout->addWidget(currentTimeLabel);
    progressLayout->addWidget(progressSlider);
    progressLayout->addWidget(totalTimeLabel);

    // Row 2: Controls
    QHBoxLayout* controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(8);

    addBtn = new QPushButton(this);
    deleteBtn = new QPushButton(this);
    infoBtn = new QPushButton(this);
    shuffleBtn = new QPushButton(this);
    backBtn = new QPushButton(this);
    playPauseBtn = new QPushButton(this);
    playNextBtn = new QPushButton(this);
    loopBtn = new QPushButton(this);
    rateBtn = new QPushButton(" 1.0x", this);
    queueBtn = new QPushButton(this);
    volBtn = new QPushButton(this);

    addBtn->setToolTip("Add Audio Files (Multi-select)");
    deleteBtn->setToolTip("Remove Selected Track (Del)");
    infoBtn->setToolTip("Song Properties & Metadata");
    shuffleBtn->setToolTip("Shuffle: Off (S)");
    backBtn->setToolTip("Previous Track (P)");
    playPauseBtn->setToolTip("Play / Pause (Space)");
    playNextBtn->setToolTip("Next Track (N)");
    loopBtn->setToolTip("Loop: Off (L)");
    rateBtn->setToolTip("Playback Speed (0.75x – 2.0x)");
    queueBtn->setToolTip("Toggle Queue & History Panel (Q)");
    volBtn->setToolTip("Mute / Unmute (M)");

    addBtn->setIcon(QIcon(iconPath + "Add_file_Dark.svg"));
    deleteBtn->setIcon(QIcon(iconPath + "Trash_Icon_Dark.svg"));
    infoBtn->setIcon(QIcon(iconPath + "Settings_Icon_Dark.svg"));
    shuffleBtn->setIcon(QIcon(iconPath + "Shuffle_Icon_Dark.svg"));
    backBtn->setIcon(QIcon(iconPath + "Previous_Icon_Dark.svg"));
    playPauseBtn->setIcon(QIcon(iconPath + "Play_Icon.svg"));
    playNextBtn->setIcon(QIcon(iconPath + "Next_Icon_Dark.svg"));
    loopBtn->setIcon(QIcon(iconPath + "Loop_Icon_Dark.svg"));
    rateBtn->setIcon(QIcon(iconPath + "Rate_Icon_Dark.svg"));
    queueBtn->setIcon(QIcon(iconPath + "Playlist_Active.svg"));
    queueBtn->setProperty("active", true);
    volBtn->setIcon(QIcon(iconPath + "Volume_Icon_Dark.svg"));

    QSize smallIcon(20, 20);
    QSize mainIcon(32, 32);

    addBtn->setIconSize(smallIcon);
    deleteBtn->setIconSize(smallIcon);
    infoBtn->setIconSize(smallIcon);
    shuffleBtn->setIconSize(smallIcon);
    loopBtn->setIconSize(smallIcon);
    rateBtn->setIconSize(QSize(16, 16));
    rateBtn->setMinimumWidth(68);
    queueBtn->setIconSize(smallIcon);
    volBtn->setIconSize(smallIcon);
    backBtn->setIconSize(QSize(24, 24));
    playPauseBtn->setIconSize(mainIcon);
    playNextBtn->setIconSize(QSize(24, 24));

    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(100);
    volumeSlider->setFixedWidth(96);
    volumeSlider->setToolTip("Volume: 100%");

    controlsLayout->addWidget(addBtn);
    controlsLayout->addWidget(deleteBtn);
    controlsLayout->addWidget(infoBtn);
    controlsLayout->addStretch();
    controlsLayout->addWidget(shuffleBtn);
    controlsLayout->addWidget(backBtn);
    controlsLayout->addWidget(playPauseBtn);
    controlsLayout->addWidget(playNextBtn);
    controlsLayout->addWidget(loopBtn);
    controlsLayout->addStretch();
    controlsLayout->addWidget(rateBtn);
    controlsLayout->addWidget(queueBtn);
    controlsLayout->addWidget(volBtn);
    controlsLayout->addWidget(volumeSlider);

    bottomLayout->addLayout(progressLayout);
    bottomLayout->addLayout(controlsLayout);
    mainLayout->addWidget(bottomBar);

    // --- 5. AUDIO PLAYER ---
    player = new AudioPlayer(this);
    player->setVolume(1.0);

    // --- 6. CONNECTIONS ---
    connect(addBtn, &QPushButton::clicked, this, &MusicPlayerGUI::addSong);
    connect(deleteBtn, &QPushButton::clicked, this, &MusicPlayerGUI::removeSong);
    connect(infoBtn, &QPushButton::clicked, this, &MusicPlayerGUI::showSongInfo);
    connect(clearQueueBtn, &QPushButton::clicked, this, &MusicPlayerGUI::clearQueue);

    connect(playlistView, &QListWidget::itemDoubleClicked, this, &MusicPlayerGUI::playSelectedSong);
    connect(playlistView, &QListWidget::customContextMenuRequested, this, &MusicPlayerGUI::showPlaylistContextMenu);
    connect(searchInput, &QLineEdit::textChanged, this, &MusicPlayerGUI::updatePlaylistView);

    connect(shuffleBtn, &QPushButton::clicked, this, &MusicPlayerGUI::toggleShuffle);
    connect(backBtn, &QPushButton::clicked, this, &MusicPlayerGUI::goBack);
    connect(playPauseBtn, &QPushButton::clicked, this, &MusicPlayerGUI::togglePlayPause);
    connect(playNextBtn, &QPushButton::clicked, this, &MusicPlayerGUI::playNext);
    connect(loopBtn, &QPushButton::clicked, this, &MusicPlayerGUI::cycleLoopMode);
    connect(rateBtn, &QPushButton::clicked, this, &MusicPlayerGUI::cyclePlaybackRate);
    connect(queueBtn, &QPushButton::clicked, this, &MusicPlayerGUI::toggleSidePanel);
    connect(volBtn, &QPushButton::clicked, this, &MusicPlayerGUI::toggleMute);

    connect(player, &AudioPlayer::endOfMedia, this, &MusicPlayerGUI::onEndOfMedia);
    connect(player, &AudioPlayer::playbackStateChanged, this, &MusicPlayerGUI::onPlaybackStateChanged);
    connect(player, &AudioPlayer::metaDataUpdated, this, &MusicPlayerGUI::onMetaDataUpdated);
    connect(player, &AudioPlayer::durationChanged, this, &MusicPlayerGUI::onDurationChanged);
    connect(player, &AudioPlayer::positionChanged, this, &MusicPlayerGUI::onPositionChanged);
    connect(volumeSlider, &QSlider::valueChanged, this, &MusicPlayerGUI::onVolumeChanged);
    connect(progressSlider, &QSlider::sliderMoved, this, &MusicPlayerGUI::onSeek);

    setupShortcuts();
    updatePlaylistView();
    updateSidePanels();
    if (ctrl.getCurrentSong()) {
        loadTrack(ctrl.getCurrentSong(), false);
    } else {
        updateNowPlayingUI();
    }
    playlistView->setFocus();
}

QString MusicPlayerGUI::resolveAssetDir(const QString& dirName) const {
    const QStringList candidates = {
        QCoreApplication::applicationDirPath() + "/" + dirName,
        QCoreApplication::applicationDirPath() + "/../" + dirName,
        QCoreApplication::applicationDirPath() + "/../../" + dirName,
        QDir::currentPath() + "/" + dirName,
        QDir::currentPath() + "/../" + dirName
    };
    for (const QString& candidate : candidates) {
        if (QDir(candidate).exists()) {
            return QDir(candidate).absolutePath() + "/";
        }
    }
    return dirName + "/";
}

QString MusicPlayerGUI::resolvePlaylistFilePath() const {
    QDir rootDir(QFileInfo(iconPath).absolutePath());
    for (int i = 0; i < 4; ++i) {
        if (rootDir.exists("QTtest.pro") || rootDir.exists("assets")) {
            return rootDir.filePath("playlist.txt");
        }
        if (!rootDir.cdUp()) break;
    }
    return QDir::current().filePath("playlist.txt");
}

void MusicPlayerGUI::setupShortcuts() {
    auto* spaceShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(spaceShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) togglePlayPause();
    });

    auto* nextShortcut = new QShortcut(QKeySequence(Qt::Key_N), this);
    connect(nextShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) playNext();
    });

    auto* prevShortcut = new QShortcut(QKeySequence(Qt::Key_P), this);
    connect(prevShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) goBack();
    });

    auto* muteShortcut = new QShortcut(QKeySequence(Qt::Key_M), this);
    connect(muteShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) toggleMute();
    });

    auto* shuffleShortcut = new QShortcut(QKeySequence(Qt::Key_S), this);
    connect(shuffleShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) toggleShuffle();
    });

    auto* loopShortcut = new QShortcut(QKeySequence(Qt::Key_L), this);
    connect(loopShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) cycleLoopMode();
    });

    auto* queueShortcut = new QShortcut(QKeySequence(Qt::Key_Q), this);
    connect(queueShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) toggleSidePanel();
    });

    auto* delShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), this);
    connect(delShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) removeSong();
    });

    auto* enqueueShortcut = new QShortcut(QKeySequence(Qt::Key_E), this);
    connect(enqueueShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) enqueueSelectedSong();
    });

    auto* infoShortcut = new QShortcut(QKeySequence(Qt::Key_I), this);
    connect(infoShortcut, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) showSongInfo();
    });

    auto* seekFwd = new QShortcut(QKeySequence(Qt::Key_Right), this);
    connect(seekFwd, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) player->setPosition(player->position() + 5000);
    });

    auto* seekBack = new QShortcut(QKeySequence(Qt::Key_Left), this);
    connect(seekBack, &QShortcut::activated, this, [this]() {
        if (!searchInput->hasFocus()) player->setPosition(qMax<qint64>(0, player->position() - 5000));
    });

    auto* escShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escShortcut, &QShortcut::activated, this, [this]() {
        if (searchInput->hasFocus()) {
            searchInput->clear();
            playlistView->setFocus();
        }
    });
}

void MusicPlayerGUI::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MusicPlayerGUI::dropEvent(QDropEvent* event) {
    static const QSet<QString> audioExts = {"mp3", "wav", "ogg", "flac", "m4a", "aac"};
    QStringList files;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            QString local = url.toLocalFile();
            if (audioExts.contains(QFileInfo(local).suffix().toLower())) {
                files.append(local);
            }
        }
    }
    if (!files.isEmpty()) {
        addFilesToPlaylist(files);
    }
}

void MusicPlayerGUI::addFilesToPlaylist(const QStringList& fileNames) {
    for (const QString& fileName : fileNames) {
        if (fileName.isEmpty()) continue;
        TrackMetadata meta = AudioPlayer::probeMetadata(fileName);
        QString title = meta.title.isEmpty() ? QFileInfo(fileName).completeBaseName() : meta.title;
        QString artist = meta.artist.isEmpty() ? "Unknown Artist" : meta.artist;
        ctrl.addSongToPlaylist(title.toStdString(), artist.toStdString(), fileName.toStdString());
    }
    updatePlaylistView();
    updateNowPlayingUI();
}

void MusicPlayerGUI::addSong() {
    QStringList fileNames = QFileDialog::getOpenFileNames(
        this, "Select Music", "",
        "Audio Files (*.mp3 *.wav *.ogg *.flac *.m4a)");
    if (!fileNames.isEmpty()) {
        addFilesToPlaylist(fileNames);
    }
}

Song* MusicPlayerGUI::songFromItem(QListWidgetItem* item) const {
    if (!item) return nullptr;
    quintptr ptr = item->data(Qt::UserRole).value<quintptr>();
    return reinterpret_cast<Song*>(ptr);
}

void MusicPlayerGUI::removeSong() {
    QListWidgetItem* item = playlistView->currentItem();
    Song* target = songFromItem(item);
    if (!target) {
        QMessageBox::warning(this, "Warning", "Please select a song to delete.");
        return;
    }

    bool removedCurrent = (target == ctrl.getCurrentSong());
    ctrl.removeSong(target);
    updatePlaylistView();
    updateSidePanels();

    if (ctrl.getPlaylist().getHead() == nullptr) {
        player->stop();
        player->setSource("");
        progressSlider->setValue(0);
        progressSlider->setMaximum(0);
        currentTimeLabel->setText("00:00");
        totalTimeLabel->setText("00:00");
    } else if (removedCurrent) {
        player->stop();
        if (ctrl.getCurrentSong()) {
            loadTrack(ctrl.getCurrentSong(), false);
        }
    }
    updateNowPlayingUI();
}

void MusicPlayerGUI::showPlaylistContextMenu(const QPoint& pos) {
    QListWidgetItem* item = playlistView->itemAt(pos);
    if (!item) return;
    playlistView->setCurrentItem(item);

    QMenu menu(this);
    QAction* playAction = menu.addAction("Play Now");
    QAction* queueAction = menu.addAction("Add to Up Next Queue");
    QAction* infoAction = menu.addAction("Song Properties");
    menu.addSeparator();
    QAction* removeAction = menu.addAction("Remove from Playlist");

    QAction* chosen = menu.exec(playlistView->viewport()->mapToGlobal(pos));
    if (chosen == playAction) {
        playSelectedSong();
    } else if (chosen == queueAction) {
        enqueueSelectedSong();
    } else if (chosen == infoAction) {
        Song* s = songFromItem(item);
        if (s) {
            loadTrack(s, false);
            showSongInfo();
        }
    } else if (chosen == removeAction) {
        removeSong();
    }
}

void MusicPlayerGUI::enqueueSelectedSong() {
    Song* s = songFromItem(playlistView->currentItem());
    if (!s) return;
    ctrl.enqueueSong(s);
    updateSidePanels();
}

void MusicPlayerGUI::clearQueue() {
    ctrl.clearQueue();
    updateSidePanels();
}

void MusicPlayerGUI::showSongInfo() {
    Song* current = ctrl.getCurrentSong();
    if (!current) {
        QMessageBox::information(this, "Song Info", "No song is currently selected.");
        return;
    }

    TrackMetadata meta = player->metadata();
    if (player->source() != QString::fromStdString(current->filePath)) {
        meta = AudioPlayer::probeMetadata(QString::fromStdString(current->filePath));
    }

    qint64 dur = player->duration() > 0 ? player->duration() : meta.durationMs;
    QString durationStr = formatTimeMs(dur);
    QString bitrateStr = (meta.bitrateKbps > 0) ? QString::number(meta.bitrateKbps) + " kb/s" : "Unknown";
    QString sampleRateStr = (meta.sampleRate > 0) ? QString::number(meta.sampleRate) + " Hz" : "44100 Hz";

    QFileInfo fileInfo(QString::fromStdString(current->filePath));
    QString format = fileInfo.suffix().toUpper();
    QString codec = meta.codec.isEmpty() ? format : meta.codec;

    QString info =
        "<h3 style='margin:0;'>" + QString::fromStdString(current->title) + "</h3>"
        "<p style='color:#4caf50; margin-top:2px;'>" + QString::fromStdString(current->artist) + "</p>"
        "<hr>"
        "<b>Technical Details:</b><br>"
        "Duration: " + durationStr + "<br>"
        "Format: " + format + " (" + codec + ")<br>"
        "Bitrate: " + bitrateStr + "<br>"
        "Sample Rate: " + sampleRateStr + "<br>"
        "<br>"
        "<b>File Path:</b><br>"
        "<span style='font-size:10px; color:#888;'>" + QString::fromStdString(current->filePath) + "</span>";

    QMessageBox::information(this, "Song Properties", info);
}

void MusicPlayerGUI::loadTrack(Song* song, bool autoPlay) {
    if (!song) return;
    QString path = QString::fromStdString(song->filePath);
    player->setSource(path);
    if (autoPlay) {
        player->play();
    }
    syncPlaylistSelection();
    updateSidePanels();
    updateNowPlayingUI();
}

void MusicPlayerGUI::playSelectedSong() {
    Song* selected = songFromItem(playlistView->currentItem());
    if (!selected) return;
    ctrl.selectSong(selected);
    loadTrack(selected, true);
}

void MusicPlayerGUI::playNext() {
    Song* nextSong = ctrl.playNext();
    if (nextSong) {
        loadTrack(nextSong, true);
    }
}

void MusicPlayerGUI::goBack() {
    if (player->position() > 2500) {
        player->setPosition(0);
        return;
    }
    Song* prevSong = ctrl.goBack();
    if (prevSong) {
        loadTrack(prevSong, true);
    }
}

void MusicPlayerGUI::togglePlayPause() {
    if (player->playbackState() == AudioPlayer::PlayingState) {
        player->pause();
    } else if (player->playbackState() == AudioPlayer::PausedState) {
        player->play();
    } else {
        Song* target = ctrl.getCurrentSong();
        if (!target) target = songFromItem(playlistView->currentItem());
        if (!target) target = ctrl.getPlaylist().getHead();
        if (target) {
            ctrl.setCurrentSong(target);
            loadTrack(target, true);
        }
    }
}

void MusicPlayerGUI::toggleShuffle() {
    bool nextState = !ctrl.isShuffle();
    ctrl.setShuffle(nextState);
    shuffleBtn->setIcon(QIcon(iconPath + (nextState ? "Shuffle_Active.svg" : "Shuffle_Icon_Dark.svg")));
    shuffleBtn->setProperty("active", nextState);
    shuffleBtn->setToolTip(nextState ? "Shuffle: On (S)" : "Shuffle: Off (S)");
    style()->unpolish(shuffleBtn);
    style()->polish(shuffleBtn);
}

void MusicPlayerGUI::cycleLoopMode() {
    using LM = MusicController::LoopMode;
    LM nextMode = LM::Off;
    switch (ctrl.getLoopMode()) {
        case LM::Off: nextMode = LM::Playlist; break;
        case LM::Playlist: nextMode = LM::Single; break;
        case LM::Single: nextMode = LM::Off; break;
    }
    ctrl.setLoopMode(nextMode);

    if (nextMode == LM::Off) {
        loopBtn->setIcon(QIcon(iconPath + "Loop_Icon_Dark.svg"));
        loopBtn->setProperty("active", false);
        loopBtn->setToolTip("Loop: Off (L)");
    } else if (nextMode == LM::Playlist) {
        loopBtn->setIcon(QIcon(iconPath + "Loop_Playlist.svg"));
        loopBtn->setProperty("active", true);
        loopBtn->setToolTip("Loop: Playlist (L)");
    } else {
        loopBtn->setIcon(QIcon(iconPath + "Single_Loop.svg"));
        loopBtn->setProperty("active", true);
        loopBtn->setToolTip("Loop: Single Track (L)");
    }
    style()->unpolish(loopBtn);
    style()->polish(loopBtn);
}

void MusicPlayerGUI::cyclePlaybackRate() {
    static const double rates[] = {0.75, 1.0, 1.25, 1.5, 2.0};
    rateIndex = (rateIndex + 1) % 5;
    double rate = rates[rateIndex];
    player->setPlaybackRate(rate);
    rateBtn->setText(QString(" %1x").arg(rate, 0, 'g', 3));
    bool active = (rateIndex != 1);
    rateBtn->setProperty("active", active);
    style()->unpolish(rateBtn);
    style()->polish(rateBtn);
}

void MusicPlayerGUI::toggleSidePanel() {
    bool show = !sidePanel->isVisible();
    sidePanel->setVisible(show);
    queueBtn->setIcon(QIcon(iconPath + (show ? "Playlist_Active.svg" : "Playlist_Icon_Dark.svg")));
    queueBtn->setProperty("active", show);
    style()->unpolish(queueBtn);
    style()->polish(queueBtn);
}

void MusicPlayerGUI::toggleMute() {
    if (isMuted) {
        isMuted = false;
        volBtn->setIcon(QIcon(iconPath + "Volume_Icon_Dark.svg"));
        volumeSlider->setValue(previousVolume > 0 ? previousVolume : 50);
    } else {
        isMuted = true;
        previousVolume = volumeSlider->value();
        volBtn->setIcon(QIcon(iconPath + "Mute_Icon_Dark.svg"));
        volumeSlider->setValue(0);
    }
}

void MusicPlayerGUI::onEndOfMedia() {
    Song* nextSong = ctrl.handleTrackEnded();
    if (nextSong) {
        loadTrack(nextSong, true);
    } else {
        updateNowPlayingUI();
    }
}

void MusicPlayerGUI::onPlaybackStateChanged(AudioPlayer::PlaybackState) {
    updatePlaybackIcons();
    updateNowPlayingUI();
}

void MusicPlayerGUI::onMetaDataUpdated() {
    updateNowPlayingUI();
}

void MusicPlayerGUI::updatePlaybackIcons() {
    bool isPlaying = (player->playbackState() == AudioPlayer::PlayingState);
    playPauseBtn->setIcon(QIcon(iconPath + (isPlaying ? "Stop_Icon.svg" : "Play_Icon.svg")));
}

void MusicPlayerGUI::updateNowPlayingUI() {
    Song* cur = ctrl.getCurrentSong();
    if (!cur) {
        nowPlayingTitle->setText("No Track Loaded");
        nowPlayingSubtitle->setText("Double-click a song or click + to add music");
        coverArtLabel->setPixmap(QPixmap(appPath + "Default_CoverArt.svg"));
        return;
    }

    QString stateStr = "Ready";
    if (player->playbackState() == AudioPlayer::PlayingState) stateStr = "Playing";
    else if (player->playbackState() == AudioPlayer::PausedState) stateStr = "Paused";

    nowPlayingTitle->setText(QString::fromStdString(cur->title));
    nowPlayingSubtitle->setText(QString("%1  •  %2").arg(QString::fromStdString(cur->artist), stateStr));

    TrackMetadata meta = player->metadata();
    if (!meta.coverArt.isNull() && player->source() == QString::fromStdString(cur->filePath)) {
        coverArtLabel->setPixmap(meta.coverArt);
    } else {
        coverArtLabel->setPixmap(QPixmap(appPath + "Default_CoverArt.svg"));
    }
}

void MusicPlayerGUI::onVolumeChanged(int value) {
    player->setVolume(value / 100.0);
    volumeSlider->setToolTip(QString("Volume: %1%").arg(value));

    if (value == 0) {
        volBtn->setIcon(QIcon(iconPath + "Mute_Icon_Dark.svg"));
        isMuted = true;
    } else {
        volBtn->setIcon(QIcon(iconPath + "Volume_Icon_Dark.svg"));
        isMuted = false;
    }
}

void MusicPlayerGUI::updatePlaylistView() {
    QString filter = searchInput ? searchInput->text().trimmed().toLower() : QString();
    Song* cur = ctrl.getCurrentSong();

    playlistView->clear();
    Song* tmp = ctrl.getPlaylist().getHead();
    int index = 1;
    while (tmp) {
        QString title = QString::fromStdString(tmp->title);
        QString artist = QString::fromStdString(tmp->artist);
        if (filter.isEmpty() || title.toLower().contains(filter) || artist.toLower().contains(filter)) {
            QString label = QString("%1.  %2  —  %3")
                                .arg(index, 2, 10, QChar('0'))
                                .arg(title, artist);
            auto* item = new QListWidgetItem(label);
            item->setData(Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(tmp)));
            playlistView->addItem(item);
            if (tmp == cur) {
                playlistView->setCurrentItem(item);
            }
        }
        tmp = tmp->next;
        ++index;
    }

    int total = ctrl.getPlaylist().size();
    trackCountLabel->setText(QString("%1 %2").arg(total).arg(total == 1 ? "track" : "tracks"));
}

void MusicPlayerGUI::syncPlaylistSelection() {
    Song* cur = ctrl.getCurrentSong();
    for (int i = 0; i < playlistView->count(); ++i) {
        QListWidgetItem* item = playlistView->item(i);
        if (songFromItem(item) == cur) {
            playlistView->setCurrentItem(item);
            break;
        }
    }
}

void MusicPlayerGUI::updateSidePanels() {
    queueView->clear();
    QNode* qNode = ctrl.getQueue().getFront();
    int qIdx = 1;
    while (qNode) {
        if (qNode->data) {
            queueView->addItem(QString("%1. %2").arg(qIdx++).arg(QString::fromStdString(qNode->data->title)));
        }
        qNode = qNode->next;
    }
    if (queueView->count() == 0) {
        auto* emptyItem = new QListWidgetItem("Queue is empty (Right-click song)");
        emptyItem->setFlags(Qt::NoItemFlags);
        queueView->addItem(emptyItem);
    }

    historyView->clear();
    SNode* sNode = ctrl.getHistory().getTop();
    int hIdx = 1;
    while (sNode && hIdx <= 20) {
        if (sNode->data) {
            historyView->addItem(QString("%1. %2").arg(hIdx++).arg(QString::fromStdString(sNode->data->title)));
        }
        sNode = sNode->next;
    }
    if (historyView->count() == 0) {
        auto* emptyItem = new QListWidgetItem("No playback history yet");
        emptyItem->setFlags(Qt::NoItemFlags);
        historyView->addItem(emptyItem);
    }
}

QString MusicPlayerGUI::formatTimeMs(qint64 ms) const {
    if (ms < 0) ms = 0;
    qint64 totalSec = ms / 1000;
    qint64 minutes = totalSec / 60;
    qint64 seconds = totalSec % 60;
    return QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));
}

void MusicPlayerGUI::onDurationChanged(qint64 durationMs) {
    progressSlider->setMaximum(static_cast<int>(durationMs / 1000));
    totalTimeLabel->setText(formatTimeMs(durationMs));
}

void MusicPlayerGUI::onPositionChanged(qint64 progressMs) {
    if (!progressSlider->isSliderDown()) {
        progressSlider->setValue(static_cast<int>(progressMs / 1000));
    }
    currentTimeLabel->setText(formatTimeMs(progressMs));
}

void MusicPlayerGUI::onSeek(int seconds) {
    player->setPosition(static_cast<qint64>(seconds) * 1000);
}
