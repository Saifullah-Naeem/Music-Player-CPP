#include "SongQueue.h"
#include <iostream>

SongQueue::SongQueue() : front(nullptr), rear(nullptr), cnt(0) {}
SongQueue::~SongQueue() {
    clear();
}

void SongQueue::clear() {
    while (!empty()) dequeue();
}

void SongQueue::enqueue(Song* s) {
    if (!s) return;
    QNode* node = new QNode(s);
    if (!rear) front = rear = node;
    else { rear->next = node; rear = node; }
    cnt++;
}

Song* SongQueue::dequeue() {
    if (!front) return nullptr;
    QNode* tmp = front;
    Song* s = tmp->data;
    front = front->next;
    if (!front) rear = nullptr;
    delete tmp;
    cnt--;
    return s;
}

bool SongQueue::empty() const { return front == nullptr; }

void SongQueue::display() const {
    if (!front) { std::cout << "Next Queue empty.\n"; return; }
    QNode* tmp = front;
    while (tmp) {
        std::cout << tmp->data->title << " | " << tmp->data->artist << std::endl;
        tmp = tmp->next;
    }
}

void SongQueue::removeAllReferences(Song* s) {
    while (front && front->data == s) {
        QNode* t = front;
        front = front->next;
        delete t;
        cnt--;
    }
    if (!front) { rear = nullptr; return; }
    QNode* cur = front;
    while (cur->next) {
        if (cur->next->data == s) {
            QNode* t = cur->next;
            cur->next = t->next;
            if (t == rear) rear = cur;
            delete t;
            cnt--;
        } else cur = cur->next;
    }
}
