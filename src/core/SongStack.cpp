#include "SongStack.h"
#include <iostream>

SongStack::SongStack() : top(nullptr), cnt(0) {}
SongStack::~SongStack() { clear(); }

void SongStack::clear() {
    while (!empty()) pop();
}

void SongStack::push(Song* s) {
    if (!s) return;
    SNode* node = new SNode(s);
    node->next = top;
    top = node;
    cnt++;
}

Song* SongStack::pop() {
    if (!top) return nullptr;
    SNode* tmp = top;
    Song* s = tmp->data;
    top = top->next;
    delete tmp;
    cnt--;
    return s;
}

bool SongStack::empty() const { return top == nullptr; }

void SongStack::display() const {
    if (!top) { std::cout << "History empty.\n"; return; }
    SNode* tmp = top;
    while (tmp) {
        std::cout << tmp->data->title << " | " << tmp->data->artist << std::endl;
        tmp = tmp->next;
    }
}

void SongStack::removeAllReferences(Song* s) {
    SNode* cur = top;
    SNode* filtered = nullptr;
    int newCount = 0;

    while (cur) {
        SNode* next = cur->next;
        if (cur->data != s) {
            cur->next = filtered;
            filtered = cur;
            newCount++;
        } else {
            delete cur;
        }
        cur = next;
    }

    SNode* rev = nullptr;
    cur = filtered;
    while (cur) {
        SNode* next = cur->next;
        cur->next = rev;
        rev = cur;
        cur = next;
    }

    top = rev;
    cnt = newCount;
}
