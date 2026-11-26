#include "AudioPlayer.h"
#include <QFileInfo>
#include <QImage>

#ifdef USE_QT_MULTIMEDIA
#include <QUrl>
#include <QVariant>

AudioPlayer::AudioPlayer(QObject* parent) : QObject(parent) {
    mediaPlayer = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    mediaPlayer->setAudioOutput(audioOutput);
    audioOutput->setVolume(1.0f);

    connect(mediaPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        currentMeta.durationMs = dur;
        emit durationChanged(dur);
    });
    connect(mediaPlayer, &QMediaPlayer::positionChanged, this, &AudioPlayer::positionChanged);
    connect(mediaPlayer, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState st) {
        PlaybackState mapped = StoppedState;
        if (st == QMediaPlayer::PlayingState) mapped = PlayingState;
        else if (st == QMediaPlayer::PausedState) mapped = PausedState;
        emit playbackStateChanged(mapped);
    });
    connect(mediaPlayer, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::EndOfMedia) {
            emit endOfMedia();
        } else if (st == QMediaPlayer::LoadedMedia) {
            refreshQtMetadata();
        }
    });
    connect(mediaPlayer, &QMediaPlayer::metaDataChanged, this, &AudioPlayer::refreshQtMetadata);
    connect(mediaPlayer, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString& err) {
        if (!err.isEmpty()) emit errorOccurred(err);
    });
}

AudioPlayer::~AudioPlayer() = default;

void AudioPlayer::setSource(const QString& filePath) {
    currentFilePath = filePath;
    currentMeta = TrackMetadata{};
    if (filePath.isEmpty()) {
        mediaPlayer->setSource(QUrl());
        emit metaDataUpdated();
        return;
    }
    mediaPlayer->setSource(QUrl::fromLocalFile(filePath));
}

void AudioPlayer::play() {
    if (currentFilePath.isEmpty()) return;
    mediaPlayer->play();
}

void AudioPlayer::pause() {
    mediaPlayer->pause();
}

void AudioPlayer::stop() {
    mediaPlayer->stop();
}

void AudioPlayer::setPosition(qint64 ms) {
    mediaPlayer->setPosition(ms);
}

void AudioPlayer::setVolume(double volume01) {
    currentVolume = qBound(0.0, volume01, 1.0);
    audioOutput->setVolume(static_cast<float>(currentVolume));
}

void AudioPlayer::setPlaybackRate(double rate) {
    currentRate = qBound(0.5, rate, 2.0);
    mediaPlayer->setPlaybackRate(currentRate);
}

qint64 AudioPlayer::duration() const {
    return mediaPlayer->duration();
}

qint64 AudioPlayer::position() const {
    return mediaPlayer->position();
}

AudioPlayer::PlaybackState AudioPlayer::playbackState() const {
    switch (mediaPlayer->playbackState()) {
        case QMediaPlayer::PlayingState: return PlayingState;
        case QMediaPlayer::PausedState: return PausedState;
        default: return StoppedState;
    }
}

void AudioPlayer::refreshQtMetadata() {
    QMediaMetaData meta = mediaPlayer->metaData();
    QFileInfo info(currentFilePath);

    QString t = meta.stringValue(QMediaMetaData::Title);
    currentMeta.title = t.isEmpty() ? info.completeBaseName() : t;
    QString a = meta.stringValue(QMediaMetaData::ContributingArtist);
    if (a.isEmpty()) a = meta.stringValue(QMediaMetaData::Author);
    currentMeta.artist = a.isEmpty() ? "Unknown Artist" : a;
    currentMeta.album = meta.stringValue(QMediaMetaData::AlbumTitle);
    currentMeta.codec = meta.stringValue(QMediaMetaData::AudioCodec);
    if (currentMeta.codec.isEmpty()) currentMeta.codec = info.suffix().toUpper();
    currentMeta.bitrateKbps = meta.value(QMediaMetaData::AudioBitRate).toInt() / 1000;
    currentMeta.durationMs = mediaPlayer->duration();

    QVariant artVar = meta.value(QMediaMetaData::CoverArtImage);
    if (!artVar.isValid()) artVar = meta.value(QMediaMetaData::ThumbnailImage);
    if (artVar.canConvert<QImage>()) {
        QImage img = artVar.value<QImage>();
        if (!img.isNull()) currentMeta.coverArt = QPixmap::fromImage(img);
    }
    emit metaDataUpdated();
}

TrackMetadata AudioPlayer::probeMetadata(const QString& filePath) {
    TrackMetadata meta;
    QFileInfo info(filePath);
    meta.title = info.completeBaseName();
    meta.artist = "Unknown Artist";
    meta.codec = info.suffix().toUpper();
    return meta;
}

#else

#include <QMetaObject>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <pulse/error.h>
#include <pulse/simple.h>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/dict.h>
#include <libavutil/opt.h>
#include <libswresample/swresample.h>
}

namespace {
QString readTag(AVDictionary* dict, const char* key) {
    if (!dict) return {};
    AVDictionaryEntry* entry = av_dict_get(dict, key, nullptr, AV_DICT_IGNORE_SUFFIX);
    if (entry && entry->value) {
        return QString::fromUtf8(entry->value).trimmed();
    }
    return {};
}
} // namespace

TrackMetadata AudioPlayer::probeMetadata(const QString& filePath) {
    TrackMetadata meta;
    QFileInfo info(filePath);
    meta.title = info.completeBaseName();
    meta.artist = "Unknown Artist";
    meta.codec = info.suffix().toUpper();

    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, filePath.toUtf8().constData(), nullptr, nullptr) < 0) {
        return meta;
    }

    if (avformat_find_stream_info(fmtCtx, nullptr) >= 0) {
        if (fmtCtx->duration > 0) {
            meta.durationMs = fmtCtx->duration / (AV_TIME_BASE / 1000);
        }

        int audioStreamIdx = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        AVDictionary* streamMeta = nullptr;
        if (audioStreamIdx >= 0) {
            AVStream* st = fmtCtx->streams[audioStreamIdx];
            streamMeta = st->metadata;
            if (st->codecpar) {
                const AVCodec* dec = avcodec_find_decoder(st->codecpar->codec_id);
                if (dec && dec->name) {
                    meta.codec = QString::fromUtf8(dec->name).toUpper();
                }
                meta.sampleRate = st->codecpar->sample_rate;
                int64_t br = st->codecpar->bit_rate > 0 ? st->codecpar->bit_rate : fmtCtx->bit_rate;
                meta.bitrateKbps = static_cast<int>(br / 1000);
            }
        }

        QString t = readTag(fmtCtx->metadata, "title");
        if (t.isEmpty()) t = readTag(streamMeta, "title");
        if (!t.isEmpty()) meta.title = t;

        QString a = readTag(fmtCtx->metadata, "artist");
        if (a.isEmpty()) a = readTag(fmtCtx->metadata, "album_artist");
        if (a.isEmpty()) a = readTag(streamMeta, "artist");
        if (!a.isEmpty()) meta.artist = a;

        QString alb = readTag(fmtCtx->metadata, "album");
        if (alb.isEmpty()) alb = readTag(streamMeta, "album");
        meta.album = alb;

        for (unsigned int i = 0; i < fmtCtx->nb_streams; ++i) {
            AVStream* st = fmtCtx->streams[i];
            if (st->disposition & AV_DISPOSITION_ATTACHED_PIC) {
                QImage img;
                if (img.loadFromData(st->attached_pic.data, st->attached_pic.size)) {
                    meta.coverArt = QPixmap::fromImage(img);
                    break;
                }
            }
        }
    }

    avformat_close_input(&fmtCtx);
    return meta;
}

AudioPlayer::AudioPlayer(QObject* parent) : QObject(parent) {
    uiTimer = new QTimer(this);
    uiTimer->setInterval(120);
    connect(uiTimer, &QTimer::timeout, this, [this]() {
        if (isPlaying.load() && !isPaused.load()) {
            emit positionChanged(currentPosMs.load());
        }
    });
}

AudioPlayer::~AudioPlayer() {
    stopWorker();
}

void AudioPlayer::stopWorker() {
    playbackGeneration.fetch_add(1);
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        stopRequested.store(true);
        isPaused.store(false);
        isPlaying.store(false);
    }
    stateCv.notify_all();
    if (workerThread.joinable()) {
        workerThread.join();
    }
}

void AudioPlayer::setSource(const QString& filePath) {
    stopWorker();
    if (uiTimer) uiTimer->stop();

    currentFilePath = filePath;
    currentPosMs.store(0);
    totalDurMs.store(0);
    seekTargetMs.store(-1);

    if (filePath.isEmpty()) {
        currentMeta = TrackMetadata{};
        emit durationChanged(0);
        emit positionChanged(0);
        emit playbackStateChanged(StoppedState);
        emit metaDataUpdated();
        return;
    }

    currentMeta = probeMetadata(filePath);
    totalDurMs.store(currentMeta.durationMs);
    emit durationChanged(currentMeta.durationMs);
    emit positionChanged(0);
    emit metaDataUpdated();
}

void AudioPlayer::play() {
    if (currentFilePath.isEmpty()) return;

    if (isPlaying.load() && isPaused.load()) {
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            isPaused.store(false);
        }
        stateCv.notify_all();
        if (uiTimer) uiTimer->start();
        emit playbackStateChanged(PlayingState);
        return;
    }

    if (isPlaying.load() && !isPaused.load()) {
        return;
    }

    stopWorker();
    stopRequested.store(false);
    isPaused.store(false);
    isPlaying.store(true);
    int gen = playbackGeneration.fetch_add(1) + 1;

    if (uiTimer) uiTimer->start();
    emit playbackStateChanged(PlayingState);

    QString pathCopy = currentFilePath;
    workerThread = std::thread(&AudioPlayer::playbackLoop, this, pathCopy, gen);
}

void AudioPlayer::pause() {
    if (!isPlaying.load() || isPaused.load()) return;
    {
        std::lock_guard<std::mutex> lock(stateMutex);
        isPaused.store(true);
    }
    if (uiTimer) uiTimer->stop();
    emit playbackStateChanged(PausedState);
}

void AudioPlayer::stop() {
    stopWorker();
    if (uiTimer) uiTimer->stop();
    currentPosMs.store(0);
    emit positionChanged(0);
    emit playbackStateChanged(StoppedState);
}

void AudioPlayer::setPosition(qint64 ms) {
    qint64 clamped = qBound<qint64>(0, ms, totalDurMs.load() > 0 ? totalDurMs.load() : ms);
    seekTargetMs.store(clamped);
    currentPosMs.store(clamped);
    emit positionChanged(clamped);
    stateCv.notify_all();
}

void AudioPlayer::setVolume(double volume01) {
    currentVolume = qBound(0.0, volume01, 1.0);
    atomicVolume.store(currentVolume);
}

void AudioPlayer::setPlaybackRate(double rate) {
    currentRate = qBound(0.5, rate, 2.0);
    atomicRate.store(currentRate);
}

qint64 AudioPlayer::duration() const {
    return totalDurMs.load();
}

qint64 AudioPlayer::position() const {
    return currentPosMs.load();
}

AudioPlayer::PlaybackState AudioPlayer::playbackState() const {
    if (!isPlaying.load()) return StoppedState;
    if (isPaused.load()) return PausedState;
    return PlayingState;
}

void AudioPlayer::playbackLoop(QString filePath, int generation) {
    AVFormatContext* fmtCtx = nullptr;
    if (avformat_open_input(&fmtCtx, filePath.toUtf8().constData(), nullptr, nullptr) < 0) {
        QMetaObject::invokeMethod(this, [this, generation]() {
            if (playbackGeneration.load() == generation) {
                isPlaying.store(false);
                if (uiTimer) uiTimer->stop();
                emit playbackStateChanged(StoppedState);
                emit errorOccurred("Could not open audio file.");
            }
        }, Qt::QueuedConnection);
        return;
    }

    if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
        avformat_close_input(&fmtCtx);
        return;
    }

    int streamIndex = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (streamIndex < 0) {
        avformat_close_input(&fmtCtx);
        return;
    }

    AVStream* stream = fmtCtx->streams[streamIndex];
    const AVCodec* decoder = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!decoder) {
        avformat_close_input(&fmtCtx);
        return;
    }

    AVCodecContext* codecCtx = avcodec_alloc_context3(decoder);
    avcodec_parameters_to_context(codecCtx, stream->codecpar);
    if (avcodec_open2(codecCtx, decoder, nullptr) < 0) {
        avcodec_free_context(&codecCtx);
        avformat_close_input(&fmtCtx);
        return;
    }

    const int outSampleRate = 44100;
    const int outChannels = 2;
    AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
    AVChannelLayout inLayout = codecCtx->ch_layout;
    if (inLayout.nb_channels <= 0) {
        av_channel_layout_default(&inLayout, 2);
    }

    SwrContext* swr = nullptr;
    if (swr_alloc_set_opts2(&swr,
                            &outLayout, AV_SAMPLE_FMT_S16, outSampleRate,
                            &inLayout, codecCtx->sample_fmt, codecCtx->sample_rate,
                            0, nullptr) < 0 ||
        swr_init(swr) < 0) {
        if (swr) swr_free(&swr);
        avcodec_free_context(&codecCtx);
        avformat_close_input(&fmtCtx);
        return;
    }

    pa_sample_spec spec{};
    spec.format = PA_SAMPLE_S16LE;
    spec.rate = outSampleRate;
    spec.channels = outChannels;
    int paErr = 0;
    pa_simple* pa = pa_simple_new(nullptr, "MusicPlayer", PA_STREAM_PLAYBACK, nullptr,
                                  "Music Playback", &spec, nullptr, nullptr, &paErr);

    AVPacket* pkt = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    std::vector<int16_t> outBuf;
    bool finishedNaturally = false;

    while (!stopRequested.load()) {
        {
            std::unique_lock<std::mutex> lock(stateMutex);
            stateCv.wait(lock, [this]() {
                return stopRequested.load() || !isPaused.load();
            });
        }
        if (stopRequested.load()) break;

        qint64 pendingSeek = seekTargetMs.exchange(-1);
        if (pendingSeek >= 0) {
            int64_t ts = av_rescale_q(pendingSeek, AVRational{1, 1000}, stream->time_base);
            av_seek_frame(fmtCtx, streamIndex, ts, AVSEEK_FLAG_BACKWARD);
            avcodec_flush_buffers(codecCtx);
            swr_init(swr);
        }

        int readRet = av_read_frame(fmtCtx, pkt);
        if (readRet < 0) {
            finishedNaturally = true;
            break;
        }

        if (pkt->stream_index != streamIndex) {
            av_packet_unref(pkt);
            continue;
        }

        if (avcodec_send_packet(codecCtx, pkt) >= 0) {
            while (!stopRequested.load()) {
                int recvRet = avcodec_receive_frame(codecCtx, frame);
                if (recvRet == AVERROR(EAGAIN) || recvRet == AVERROR_EOF) break;
                if (recvRet < 0) break;

                if (frame->pts != AV_NOPTS_VALUE) {
                    qint64 ptsMs = av_rescale_q(frame->pts, stream->time_base, AVRational{1, 1000});
                    currentPosMs.store(ptsMs);
                }

                double rate = atomicRate.load();
                int targetOutRate = std::max(8000, static_cast<int>(outSampleRate / rate));
                int maxOutSamples = av_rescale_rnd(
                    swr_get_delay(swr, codecCtx->sample_rate) + frame->nb_samples,
                    targetOutRate, codecCtx->sample_rate, AV_ROUND_UP);

                outBuf.resize(static_cast<size_t>(maxOutSamples) * outChannels);
                uint8_t* dstPtr = reinterpret_cast<uint8_t*>(outBuf.data());
                int converted = swr_convert(swr, &dstPtr, maxOutSamples,
                                            const_cast<const uint8_t**>(frame->extended_data),
                                            frame->nb_samples);

                if (converted > 0) {
                    size_t sampleCount = static_cast<size_t>(converted) * outChannels;
                    double vol = atomicVolume.load();
                    if (vol < 0.999) {
                        for (size_t i = 0; i < sampleCount; ++i) {
                            outBuf[i] = static_cast<int16_t>(outBuf[i] * vol);
                        }
                    }

                    // Adjust playback speed by resampling ratio cleanly when rate != 1.0
                    if (std::abs(rate - 1.0) > 0.01) {
                        size_t resampledFrames = std::max<size_t>(1, static_cast<size_t>(converted / rate));
                        std::vector<int16_t> speedBuf(resampledFrames * outChannels);
                        for (size_t f = 0; f < resampledFrames; ++f) {
                            size_t srcF = std::min<size_t>(static_cast<size_t>(converted - 1),
                                                           static_cast<size_t>(f * rate));
                            speedBuf[f * 2] = outBuf[srcF * 2];
                            speedBuf[f * 2 + 1] = outBuf[srcF * 2 + 1];
                        }
                        if (pa) {
                            pa_simple_write(pa, speedBuf.data(), speedBuf.size() * sizeof(int16_t), &paErr);
                        } else {
                            auto sleepUs = static_cast<int64_t>(resampledFrames * 1000000.0 / outSampleRate);
                            std::this_thread::sleep_for(std::chrono::microseconds(sleepUs));
                        }
                    } else {
                        if (pa) {
                            pa_simple_write(pa, outBuf.data(), sampleCount * sizeof(int16_t), &paErr);
                        } else {
                            auto sleepUs = static_cast<int64_t>(converted * 1000000.0 / outSampleRate);
                            std::this_thread::sleep_for(std::chrono::microseconds(sleepUs));
                        }
                    }
                }
                av_frame_unref(frame);

                if (seekTargetMs.load() >= 0 || isPaused.load()) break;
            }
        }
        av_packet_unref(pkt);
    }

    if (pa) {
        if (finishedNaturally && !stopRequested.load()) {
            pa_simple_drain(pa, &paErr);
        }
        pa_simple_free(pa);
    }

    av_frame_free(&frame);
    av_packet_free(&pkt);
    swr_free(&swr);
    avcodec_free_context(&codecCtx);
    avformat_close_input(&fmtCtx);

    if (finishedNaturally && !stopRequested.load()) {
        QMetaObject::invokeMethod(this, [this, generation]() {
            if (playbackGeneration.load() == generation) {
                isPlaying.store(false);
                isPaused.store(false);
                if (uiTimer) uiTimer->stop();
                emit positionChanged(totalDurMs.load());
                emit playbackStateChanged(StoppedState);
                emit endOfMedia();
            }
        }, Qt::QueuedConnection);
    }
}

#endif
