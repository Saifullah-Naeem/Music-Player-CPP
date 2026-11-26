#ifndef SONGQUEUE_H
#define SONGQUEUE_H

#include "Playlist.h"

struct QNode {
    Song* data;
    QNode* next;
    QNode(Song* s) : data(s), next(nullptr) {}
};

class SongQueue {
private:
    QNode* front;
    QNode* rear;
    int cnt;

public:
    SongQueue();
    ~SongQueue();

    void enqueue(Song* s);
    Song* dequeue();
    bool empty() const;
    int size() const { return cnt; }
    void clear();

    void display() const;
    void removeAllReferences(Song* s);

    QNode* getFront() const { return front; }
};

#endif
