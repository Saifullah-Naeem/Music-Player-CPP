#pragma once
#include <random>
#include "Playlist.h"
#include "SongQueue.h"
#include "SongStack.h"

class MusicController {
public:
    enum class LoopMode {
        Off = 0,
        Playlist = 1,
        Single = 2
    };

private:
    Playlist playlist;
    SongQueue nextQueue;
    SongStack history;
    Song* current;
    LoopMode loopMode;
    bool shuffleEnabled;
    std::mt19937 rng;

public:
    MusicController();

    Playlist& getPlaylist() { return playlist; }
    const Playlist& getPlaylist() const { return playlist; }
    const SongQueue& getQueue() const { return nextQueue; }
    const SongStack& getHistory() const { return history; }

    void initializeStorage(const std::string& storagePath);

    Song* addSongToPlaylist(const std::string& title, const std::string& artist, const std::string& filePath);
    void removeSongFromPlaylist(const std::string& title);
    void removeSong(Song* target);

    void enqueueSong(Song* s);
    void clearQueue();

    Song* selectSong(Song* s);
    Song* playNext();
    Song* handleTrackEnded();
    Song* goBack();

    void setCurrentSong(Song* s);
    Song* getCurrentSong() const { return current; }

    void setLoopMode(LoopMode mode) { loopMode = mode; }
    LoopMode getLoopMode() const { return loopMode; }

    void setShuffle(bool enabled) { shuffleEnabled = enabled; }
    bool isShuffle() const { return shuffleEnabled; }
};
