#pragma once

#include <QObject>
#include <QPixmap>
#include <QString>

struct TrackMetadata {
    QString title;
    QString artist;
    QString album;
    QString codec;
    int bitrateKbps = 0;
    int sampleRate = 0;
    qint64 durationMs = 0;
    QPixmap coverArt;
};

#ifdef USE_QT_MULTIMEDIA
#include <QAudioOutput>
#include <QMediaMetaData>
#include <QMediaPlayer>
#else
#include <QTimer>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#endif

class AudioPlayer : public QObject {
    Q_OBJECT

public:
    enum PlaybackState {
        StoppedState = 0,
        PlayingState = 1,
        PausedState = 2
    };

    explicit AudioPlayer(QObject* parent = nullptr);
    ~AudioPlayer() override;

    void setSource(const QString& filePath);
    QString source() const { return currentFilePath; }

    void play();
    void pause();
    void stop();
    void setPosition(qint64 ms);
    void setVolume(double volume01);
    void setPlaybackRate(double rate);

    qint64 duration() const;
    qint64 position() const;
    PlaybackState playbackState() const;
    double playbackRate() const { return currentRate; }
    TrackMetadata metadata() const { return currentMeta; }

    static TrackMetadata probeMetadata(const QString& filePath);

signals:
    void durationChanged(qint64 durationMs);
    void positionChanged(qint64 positionMs);
    void playbackStateChanged(AudioPlayer::PlaybackState state);
    void endOfMedia();
    void metaDataUpdated();
    void errorOccurred(const QString& message);

private:
    QString currentFilePath;
    TrackMetadata currentMeta;
    double currentVolume = 1.0;
    double currentRate = 1.0;

#ifdef USE_QT_MULTIMEDIA
    QMediaPlayer* mediaPlayer = nullptr;
    QAudioOutput* audioOutput = nullptr;
    void refreshQtMetadata();
#else
    std::thread workerThread;
    mutable std::mutex stateMutex;
    std::condition_variable stateCv;

    std::atomic<bool> stopRequested{false};
    std::atomic<bool> isPlaying{false};
    std::atomic<bool> isPaused{false};
    std::atomic<qint64> seekTargetMs{-1};
    std::atomic<qint64> currentPosMs{0};
    std::atomic<qint64> totalDurMs{0};
    std::atomic<double> atomicVolume{1.0};
    std::atomic<double> atomicRate{1.0};
    std::atomic<int> playbackGeneration{0};

    QTimer* uiTimer = nullptr;

    void stopWorker();
    void playbackLoop(QString filePath, int generation);
#endif
};
