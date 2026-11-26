#pragma once
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QStyle>
#include <QTime>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>
#include "audio/AudioPlayer.h"
#include "core/MusicController.h"

class ClickableSlider : public QSlider {
    Q_OBJECT
public:
    ClickableSlider(Qt::Orientation orientation, QWidget* parent = nullptr)
        : QSlider(orientation, parent) {}

protected:
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && width() > 0) {
            setSliderDown(true);
            double pos = qBound(0.0, event->position().x() / static_cast<double>(width()), 1.0);
            int newValue = static_cast<int>(pos * (maximum() - minimum()) + minimum());
            setValue(newValue);
            emit sliderMoved(newValue);
            QSlider::mousePressEvent(event);
        } else {
            QSlider::mousePressEvent(event);
        }
    }
};

class MusicPlayerGUI : public QWidget {
    Q_OBJECT

public:
    explicit MusicPlayerGUI(QWidget* parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    MusicController ctrl;
    AudioPlayer* player;

    // Top Now-Playing & Search Bar
    QLabel* coverArtLabel;
    QLabel* nowPlayingTitle;
    QLabel* nowPlayingSubtitle;
    QLabel* trackCountLabel;
    QLineEdit* searchInput;

    // Playlist & Side Queue/History Panel
    QListWidget* playlistView;
    QWidget* sidePanel;
    QListWidget* queueView;
    QListWidget* historyView;
    QPushButton* clearQueueBtn;

    // Bottom Controls
    QPushButton* addBtn;
    QPushButton* deleteBtn;
    QPushButton* infoBtn;
    QPushButton* shuffleBtn;
    QPushButton* backBtn;
    QPushButton* playPauseBtn;
    QPushButton* playNextBtn;
    QPushButton* loopBtn;
    QPushButton* rateBtn;
    QPushButton* queueBtn;
    QPushButton* volBtn;

    QSlider* volumeSlider;
    ClickableSlider* progressSlider;
    QLabel* currentTimeLabel;
    QLabel* totalTimeLabel;

    // Paths & State
    QString iconPath;
    QString appPath;
    bool isMuted;
    int previousVolume;
    int rateIndex;

    QString resolveAssetDir(const QString& dirName) const;
    QString resolvePlaylistFilePath() const;
    void setupShortcuts();
    void loadTrack(Song* song, bool autoPlay);
    void updateNowPlayingUI();
    void updatePlaybackIcons();
    void updateSidePanels();
    void syncPlaylistSelection();
    void addFilesToPlaylist(const QStringList& fileNames);
    QString formatTimeMs(qint64 ms) const;
    Song* songFromItem(QListWidgetItem* item) const;

private slots:
    void addSong();
    void removeSong();
    void showSongInfo();
    void showPlaylistContextMenu(const QPoint& pos);
    void enqueueSelectedSong();
    void clearQueue();
    void playSelectedSong();
    void playNext();
    void goBack();
    void togglePlayPause();

    void toggleShuffle();
    void cycleLoopMode();
    void cyclePlaybackRate();
    void toggleSidePanel();
    void toggleMute();

    void onEndOfMedia();
    void onPlaybackStateChanged(AudioPlayer::PlaybackState state);
    void onMetaDataUpdated();

    void updatePlaylistView();
    void onDurationChanged(qint64 durationMs);
    void onPositionChanged(qint64 progressMs);
    void onSeek(int seconds);
    void onVolumeChanged(int value);
};
