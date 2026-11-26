#include "Playlist.h"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace std;

Playlist::~Playlist() {
    clear();
}

void Playlist::clear() {
    Song* cur = head;
    while (cur) {
        Song* tmp = cur;
        cur = cur->next;
        delete tmp;
    }
    head = nullptr;
    total = 0;
}

Song* Playlist::getTail() const {
    if (!head) return nullptr;
    Song* tmp = head;
    while (tmp->next) tmp = tmp->next;
    return tmp;
}

Song* Playlist::addSong(const std::string& title, const std::string& artist, const std::string& filePath) {
    Song* node = new Song(title, artist, filePath);
    if (!head) head = node;
    else {
        Song* tmp = head;
        while (tmp->next) tmp = tmp->next;
        tmp->next = node;
    }
    total++;
    return node;
}

bool Playlist::removeSong(const std::string& title) {
    if (!head) return false;
    if (head->title == title) {
        Song* rem = head;
        head = head->next;
        delete rem;
        total--;
        return true;
    }
    Song* prev = head;
    Song* cur = head->next;
    while (cur) {
        if (cur->title == title) {
            prev->next = cur->next;
            delete cur;
            total--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool Playlist::removeSongNode(Song* target) {
    if (!head || !target) return false;
    if (head == target) {
        head = head->next;
        delete target;
        total--;
        return true;
    }
    Song* prev = head;
    Song* cur = head->next;
    while (cur) {
        if (cur == target) {
            prev->next = cur->next;
            delete cur;
            total--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

Song* Playlist::findByTitle(const std::string& title) const {
    Song* tmp = head;
    while (tmp) {
        if (tmp->title == title) return tmp;
        tmp = tmp->next;
    }
    return nullptr;
}

Song* Playlist::findByPath(const std::string& filePath) const {
    Song* tmp = head;
    while (tmp) {
        if (tmp->filePath == filePath) return tmp;
        tmp = tmp->next;
    }
    return nullptr;
}

Song* Playlist::getAt(int index) const {
    if (index < 0) return nullptr;
    Song* tmp = head;
    int i = 0;
    while (tmp) {
        if (i == index) return tmp;
        tmp = tmp->next;
        ++i;
    }
    return nullptr;
}

int Playlist::indexOf(Song* target) const {
    if (!target) return -1;
    Song* tmp = head;
    int i = 0;
    while (tmp) {
        if (tmp == target) return i;
        tmp = tmp->next;
        ++i;
    }
    return -1;
}

void Playlist::display() const {
    if (!head) {
        cout << "Playlist is empty.\n";
        return;
    }
    int i = 1;
    Song* tmp = head;
    while (tmp) {
        cout << i++ << ". " << tmp->title << " | " << tmp->artist << endl;
        tmp = tmp->next;
    }
}

void Playlist::saveToFile() {
    ofstream fout(storagePath);
    if (!fout) return;
    Song* tmp = head;
    while (tmp) {
        fout << tmp->title << "|" << tmp->artist << "|" << tmp->filePath << "\n";
        tmp = tmp->next;
    }
    fout.close();
}

void Playlist::loadFromFile() {
    ifstream fin(storagePath);
    if (!fin) return;
    string line;
    while (getline(fin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        stringstream ss(line);
        string title, artist, filePath;
        getline(ss, title, '|');
        getline(ss, artist, '|');
        getline(ss, filePath);
        if (!filePath.empty() && filePath.back() == '|') filePath.pop_back();
        if (title.empty() && filePath.empty()) continue;
        if (artist.empty()) artist = "Unknown Artist";
        addSong(title, artist, filePath);
    }
    fin.close();
}
