cmake_minimum_required(VERSION 3.24)
project(navplayer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
# Qt 6.7+ is required. The Qt online installer is the recommended way to get
# Qt; pass -DCMAKE_PREFIX_PATH=<path-to-Qt-install>/lib/cmake when invoking.
find_package(Qt6 6.7 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    Network
    Multimedia
    Sql
    Svg
    Concurrent
    Widgets
    ShaderTools
)

qt_standard_project_setup(REQUIRES 6.7)

# kissfft from vcpkg.
find_package(kissfft CONFIG REQUIRED COMPONENTS float)

# Optional D-Bus on Linux for MPRIS2.
if(UNIX AND NOT APPLE)
    find_package(Qt6 OPTIONAL_COMPONENTS DBus)
    if(Qt6DBus_FOUND)
        set(NAVPLAYER_HAS_MPRIS ON)
    endif()
endif()

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
set(NAVPLAYER_SOURCES
    src/main.cpp
    src/App.cpp                 src/App.h

    src/core/Settings.cpp       src/core/Settings.h
    src/core/Db.cpp             src/core/Db.h
    src/core/Secrets.cpp        src/core/Secrets.h
    src/core/HotkeyManager.cpp  src/core/HotkeyManager.h

    src/subsonic/SubsonicClient.cpp  src/subsonic/SubsonicClient.h
    src/subsonic/ServerProfile.cpp   src/subsonic/ServerProfile.h
    src/subsonic/models/Models.cpp   src/subsonic/models/Models.h

    src/library/ServerManager.cpp    src/library/ServerManager.h
    src/library/LibraryModel.cpp     src/library/LibraryModel.h
    src/library/PlaylistModel.cpp    src/library/PlaylistModel.h
    src/library/SearchModel.cpp      src/library/SearchModel.h

    src/audio/AudioEngine.cpp        src/audio/AudioEngine.h
    src/audio/DecoderThread.cpp      src/audio/DecoderThread.h
    src/audio/DspChain.cpp           src/audio/DspChain.h
    src/audio/BiquadEq.cpp           src/audio/BiquadEq.h
    src/audio/ParametricEq.cpp       src/audio/ParametricEq.h
    src/audio/EqProfileStore.cpp     src/audio/EqProfileStore.h
    src/audio/PcmTap.cpp             src/audio/PcmTap.h
    src/audio/FftAnalyzer.cpp        src/audio/FftAnalyzer.h

    src/cache/TrackCache.cpp         src/cache/TrackCache.h
    src/cache/ArtCache.cpp           src/cache/ArtCache.h

    src/playback/PlayQueue.cpp       src/playback/PlayQueue.h
)

if(NAVPLAYER_HAS_MPRIS)
    list(APPEND NAVPLAYER_SOURCES
        src/playback/Mpris.cpp       src/playback/Mpris.h)
endif()

qt_add_executable(navplayer ${NAVPLAYER_SOURCES})

# ---------------------------------------------------------------------------
# QML
# ---------------------------------------------------------------------------
set_source_files_properties(qml/themes/Theme.qml PROPERTIES
    QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(navplayer
    URI NavPlayer
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/MiniPlayer.qml

        qml/views/HomeView.qml
        qml/views/AlbumsView.qml
        qml/views/AlbumDetailView.qml
        qml/views/ArtistsView.qml
        qml/views/ArtistDetailView.qml
        qml/views/PlaylistsView.qml
        qml/views/PlaylistDetailView.qml
        qml/views/SearchView.qml
        qml/views/SettingsView.qml

        qml/components/PlayerBar.qml
        qml/components/NowPlayingBar.qml
        qml/components/TrackList.qml
        qml/components/AlbumGrid.qml
        qml/components/Cover.qml
        qml/components/EqPanel.qml
        qml/components/EqProfileList.qml
        qml/components/ServerSwitcher.qml

        qml/visualizers/VisualizerHost.qml
        qml/visualizers/BarsVisualizer.qml
        qml/visualizers/WaveformVisualizer.qml
        qml/visualizers/RadialVisualizer.qml
        qml/visualizers/ShaderVisualizer.qml

        qml/themes/Theme.qml
        qml/themes/Modern.qml
        qml/themes/Dark.qml
        qml/themes/Retro.qml
        qml/themes/CustomTheme.qml
)

# Compile GLSL → .qsb shaders for ShaderEffect.
qt_add_shaders(navplayer "viz_shaders"
    PREFIX "/shaders"
    FILES
        resources/shaders/nebula.frag
        resources/shaders/plasma.frag
)

# ---------------------------------------------------------------------------
# Linking
# ---------------------------------------------------------------------------
target_include_directories(navplayer PRIVATE src)

target_link_libraries(navplayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Multimedia
    Qt6::Sql
    Qt6::Svg
    Qt6::Concurrent
    Qt6::Widgets
    kissfft::kissfft
)

if(NAVPLAYER_HAS_MPRIS)
    target_link_libraries(navplayer PRIVATE Qt6::DBus)
    target_compile_definitions(navplayer PRIVATE NAVPLAYER_HAS_MPRIS)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS navplayer
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
qt_generate_deploy_qml_app_script(
    TARGET navplayer
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
