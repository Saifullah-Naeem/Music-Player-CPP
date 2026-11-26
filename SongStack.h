#ifndef SONGSTACK_H
#define SONGSTACK_H

#include "Playlist.h"

struct SNode {
    Song* data;
    SNode* next;
    SNode(Song* s) : data(s), next(nullptr) {}
};

class SongStack {
private:
    SNode* top;
    int cnt;

public:
    SongStack();
    ~SongStack();

    void push(Song* s);
    Song* pop();
    bool empty() const;
    int size() const { return cnt; }
    void clear();

    void display() const;
    void removeAllReferences(Song* s);

    SNode* getTop() const { return top; }
};

#endif
