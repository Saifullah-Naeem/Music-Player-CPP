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

INCLUDEPATH += src \
               src/core \
               src/audio \
               src/ui

# --- HEADERS ---
HEADERS += src/ui/MusicPlayerGUI.h \
           src/core/MusicController.h \
           src/audio/AudioPlayer.h \
           src/core/Playlist.h \
           src/core/SongQueue.h \
           src/core/SongStack.h

# --- SOURCES ---
SOURCES += src/main.cpp \
           src/ui/MusicPlayerGUI.cpp \
           src/core/MusicController.cpp \
           src/audio/AudioPlayer.cpp \
           src/core/Playlist.cpp \
           src/core/SongQueue.cpp \
           src/core/SongStack.cpp
