#pragma once
#include <string>
#include <iostream>

struct Song {
    std::string title;
    std::string artist;
    std::string filePath;
    Song* next;
    Song(const std::string& t = "", const std::string& a = "", const std::string& f = "")
        : title(t), artist(a), filePath(f), next(nullptr) {}
};

class Playlist {
private:
    Song* head;
    int total;
    std::string storagePath;

public:
    Playlist() : head(nullptr), total(0), storagePath("playlist.txt") {}
    ~Playlist();

    Song* getHead() const { return head; }
    Song* getTail() const;
    int size() const { return total; }

    void setStoragePath(const std::string& path) { storagePath = path; }
    const std::string& getStoragePath() const { return storagePath; }

    Song* addSong(const std::string& title, const std::string& artist, const std::string& filePath = "");
    bool removeSong(const std::string& title);
    bool removeSongNode(Song* target);
    void clear();

    Song* findByTitle(const std::string& title) const;
    Song* findByPath(const std::string& filePath) const;
    Song* getAt(int index) const;
    int indexOf(Song* target) const;

    void display() const;
    void saveToFile();
    void loadFromFile();

    Song* getPreviousSong(Song* current) const {
        if (!head || !current || head == current) return nullptr;
        Song* tmp = head;
        while (tmp && tmp->next) {
            if (tmp->next == current) return tmp;
            tmp = tmp->next;
        }
        return nullptr;
    }
};
