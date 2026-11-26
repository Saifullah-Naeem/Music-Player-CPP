#include "MusicController.h"
#include <iostream>
using namespace std;

MusicController::MusicController()
    : current(nullptr),
      loopMode(LoopMode::Off),
      shuffleEnabled(false),
      rng(std::random_device{}()) {}

void MusicController::initializeStorage(const std::string& storagePath) {
    playlist.clear();
    nextQueue.clear();
    history.clear();
    current = nullptr;
    playlist.setStoragePath(storagePath);
    playlist.loadFromFile();
    current = playlist.getHead();
}

Song* MusicController::addSongToPlaylist(const std::string& title, const std::string& artist, const std::string& filePath) {
    Song* existing = filePath.empty() ? nullptr : playlist.findByPath(filePath);
    if (existing) {
        return existing;
    }
    Song* added = playlist.addSong(title, artist, filePath);
    playlist.saveToFile();
    if (!current) current = playlist.getHead();
    return added;
}

void MusicController::removeSongFromPlaylist(const std::string& title) {
    Song* found = playlist.findByTitle(title);
    removeSong(found);
}

void MusicController::removeSong(Song* target) {
    if (!target) return;

    if (current == target) {
        current = target->next ? target->next : playlist.getPreviousSong(target);
    }

    nextQueue.removeAllReferences(target);
    history.removeAllReferences(target);
    playlist.removeSongNode(target);

    if (!current) {
        current = playlist.getHead();
    }
    playlist.saveToFile();
}

void MusicController::enqueueSong(Song* s) {
    if (!s) return;
    nextQueue.enqueue(s);
}

void MusicController::clearQueue() {
    nextQueue.clear();
}

void MusicController::setCurrentSong(Song* s) {
    current = s;
}

Song* MusicController::selectSong(Song* s) {
    if (!s) return nullptr;
    if (current && current != s) {
        history.push(current);
    }
    current = s;
    return current;
}

Song* MusicController::playNext() {
    Song* play = nullptr;

    if (!nextQueue.empty()) {
        play = nextQueue.dequeue();
    } else if (shuffleEnabled && playlist.size() > 1) {
        int currentIndex = playlist.indexOf(current);
        std::uniform_int_distribution<int> dist(0, playlist.size() - 1);
        int nextIdx = dist(rng);
        if (nextIdx == currentIndex) {
            nextIdx = (nextIdx + 1) % playlist.size();
        }
        play = playlist.getAt(nextIdx);
    } else {
        if (current && current->next) {
            play = current->next;
        } else if (!current) {
            play = playlist.getHead();
        } else if (loopMode == LoopMode::Playlist) {
            play = playlist.getHead();
        }
    }

    if (!play) {
        cout << "End of playlist.\n";
        return nullptr;
    }

    if (current && current != play) {
        history.push(current);
    }
    current = play;
    cout << "Playing: " << play->title << endl;
    return play;
}

Song* MusicController::handleTrackEnded() {
    if (loopMode == LoopMode::Single && current) {
        return current;
    }
    return playNext();
}

Song* MusicController::goBack() {
    Song* s = nullptr;
    while (!history.empty()) {
        Song* candidate = history.pop();
        if (candidate && candidate != current) {
            s = candidate;
            break;
        }
    }

    if (!s) {
        s = playlist.getPreviousSong(current);
    }
    if (!s && loopMode == LoopMode::Playlist && current == playlist.getHead()) {
        s = playlist.getTail();
    }

    if (!s) {
        cout << "No previous song.\n";
        return nullptr;
    }

    current = s;
    cout << "Back to: " << s->title << endl;
    return s;
}
