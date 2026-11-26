#include <cassert>
#include <cstdio>
#include <iostream>
#include "MusicController.h"
#include "Playlist.h"
#include "SongQueue.h"
#include "SongStack.h"

int main() {
    const std::string storage = "test_playlist_tmp.txt";
    std::remove(storage.c_str());

    MusicController ctrl;
    ctrl.initializeStorage(storage);
    assert(ctrl.getPlaylist().size() == 0);

    Song* s1 = ctrl.addSongToPlaylist("Midnight Echoes", "Synthwave Lab", "/tmp/a.mp3");
    Song* s2 = ctrl.addSongToPlaylist("Binary Pulse", "Linked List Collective", "/tmp/b.mp3");
    Song* s3 = ctrl.addSongToPlaylist("Stack Overflow Groove", "LIFO Beats", "/tmp/c.mp3");
    assert(ctrl.getPlaylist().size() == 3);
    assert(ctrl.getCurrentSong() == s1);

    // Duplicate path should return existing node
    assert(ctrl.addSongToPlaylist("Dup", "Dup", "/tmp/b.mp3") == s2);
    assert(ctrl.getPlaylist().size() == 3);

    // Play Next pushes previous track to History Stack
    assert(ctrl.playNext() == s2);
    assert(ctrl.getCurrentSong() == s2);
    assert(ctrl.getHistory().size() == 1);

    // Up Next Queue (FIFO) takes priority over sequential playlist traversal
    ctrl.enqueueSong(s3);
    ctrl.enqueueSong(s1);
    assert(ctrl.getQueue().size() == 2);
    assert(ctrl.playNext() == s3);
    assert(ctrl.getCurrentSong() == s3);
    assert(ctrl.playNext() == s1);
    assert(ctrl.getCurrentSong() == s1);
    assert(ctrl.getQueue().empty());

    // Go Back pops LIFO History Stack: s3 -> s2 -> s1
    assert(ctrl.goBack() == s3);
    assert(ctrl.goBack() == s2);
    assert(ctrl.goBack() == s1);

    // Loop Single repeats current track on track end
    ctrl.setLoopMode(MusicController::LoopMode::Single);
    assert(ctrl.handleTrackEnded() == s1);

    // Loop Playlist wraps from tail back to head
    ctrl.setLoopMode(MusicController::LoopMode::Playlist);
    ctrl.selectSong(s3);
    assert(ctrl.handleTrackEnded() == s1);

    // Removing a song cleans dangling references in Queue and History
    ctrl.enqueueSong(s2);
    ctrl.removeSong(s2);
    assert(ctrl.getPlaylist().size() == 2);
    assert(ctrl.getQueue().empty());

    // Persistence round-trip
    MusicController reloaded;
    reloaded.initializeStorage(storage);
    assert(reloaded.getPlaylist().size() == 2);

    std::remove(storage.c_str());
    std::cout << "ALL_DSA_TESTS_PASSED\n";
    return 0;
}
