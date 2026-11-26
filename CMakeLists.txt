cmake_minimum_required(VERSION 3.16)
project(MusicPlayer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt6 QUIET COMPONENTS Multimedia)

set(CORE_SOURCES
    src/core/Playlist.cpp
    src/core/Playlist.h
    src/core/SongQueue.cpp
    src/core/SongQueue.h
    src/core/SongStack.cpp
    src/core/SongStack.h
    src/core/MusicController.cpp
    src/core/MusicController.h
)

set(AUDIO_SOURCES
    src/audio/AudioPlayer.cpp
    src/audio/AudioPlayer.h
)

set(UI_SOURCES
    src/ui/MusicPlayerGUI.cpp
    src/ui/MusicPlayerGUI.h
)

add_executable(MusicPlayer
    src/main.cpp
    ${CORE_SOURCES}
    ${AUDIO_SOURCES}
    ${UI_SOURCES}
)

target_include_directories(MusicPlayer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/audio
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

target_link_libraries(MusicPlayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

if(Qt6Multimedia_FOUND)
    target_link_libraries(MusicPlayer PRIVATE Qt6::Multimedia)
    target_compile_definitions(MusicPlayer PRIVATE USE_QT_MULTIMEDIA)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(AUDIO_FALLBACK REQUIRED IMPORTED_TARGET
        libavformat
        libavcodec
        libavutil
        libswresample
        libpulse-simple
    )
    target_link_libraries(MusicPlayer PRIVATE PkgConfig::AUDIO_FALLBACK)
endif()

enable_testing()
add_executable(test_dsa
    tests/test_dsa.cpp
    ${CORE_SOURCES}
)
target_include_directories(test_dsa PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)
add_test(NAME dsa_unit_tests COMMAND test_dsa)
