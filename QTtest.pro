QT       += core gui widgets

qtHaveModule(multimedia) {
    QT += multimedia
    DEFINES += USE_QT_MULTIMEDIA
} else {
    CONFIG += link_pkgconfig
    PKGCONFIG += libavformat libavcodec libavutil libswresample libpulse-simple
}

TARGET = MusicPlayer
TEMPLATE = app

CONFIG += c++17

# --- HEADERS ---
HEADERS += MusicPlayerGUI.h \
           MusicController.h \
           AudioPlayer.h \
           Playlist.h \
           SongQueue.h \
           SongStack.h

# --- SOURCES ---
SOURCES += main.cpp \
           MusicPlayerGUI.cpp \
           MusicController.cpp \
           AudioPlayer.cpp \
           Playlist.cpp \
           SongQueue.cpp \
           SongStack.cpp
