cmake_minimum_required(VERSION 3.16)

project(videoPlayer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(QT_QML_GENERATE_QMLLS_INI ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 QuickDialogs2 Multimedia Widgets)

# FFmpeg 配置
set(FFMPEG_ROOT "D:/ffmpeg/ffmpeg-master-latest-win64-gpl-shared")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIB_DIR "${FFMPEG_ROOT}/lib")

# FFmpeg 库

qt_standard_project_setup(REQUIRES 6.8)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appvideoPlayer
    main.cpp
    # core
    src/core/MediaPlayerCore.cpp
    src/core/FFmpegDecoder.cpp
    src/core/AudioOutput.cpp
    src/core/VideoRenderer.cpp
    src/core/ThumbnailGenerator.cpp
    src/core/ThumbnailImageProvider.cpp
    src/core/FileScanner.cpp
    # models
    src/models/PlaylistModel.cpp
    # utils
    src/utils/HWAccelHelper.cpp
    src/utils/FFmpegLog.cpp
    src/utils/FormatHelper.cpp
    src/utils/Theme.cpp
)

qt_add_qml_module(appvideoPlayer
    URI videoPlayer
    QML_FILES
        Main.qml
        qml/AppWindow.qml
        qml/TitleBar.qml
        qml/VideoPlayerArea.qml
        qml/ControlBar.qml
        qml/ProgressBar.qml
        qml/VolumeSlider.qml
        qml/QualityMenu.qml
        qml/RateMenu.qml
        qml/EncodeMenu.qml
        qml/Sidebar.qml
        qml/PlaylistView.qml
        qml/SearchBar.qml
    RESOURCES
        resources/icons/play.svg
        resources/icons/pause.svg
        resources/icons/fullscreen.svg
        resources/icons/fullscreen_exit.svg
        resources/icons/minimize.svg
        resources/icons/maximize.svg
        resources/icons/restore.svg
        resources/icons/close.svg
        resources/icons/volume.svg
        resources/icons/volume_mute.svg
        resources/icons/folder.svg
        resources/icons/search_clear.svg
)

target_include_directories(appvideoPlayer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${FFMPEG_INCLUDE_DIR}
)

target_link_directories(appvideoPlayer PRIVATE ${FFMPEG_LIB_DIR})

target_link_libraries(appvideoPlayer PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Multimedia
    Qt6::Widgets
    avcodec
    avformat
    avfilter
    avdevice
    swscale
    swresample
    avutil
)

# Qt for iOS/macOS settings
set_target_properties(appvideoPlayer PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# 复制 FFmpeg DLL 到输出目录
add_custom_command(TARGET appvideoPlayer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/avcodec-62.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/avformat-62.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/avutil-60.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/swscale-9.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/swresample-6.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/avfilter-11.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${FFMPEG_ROOT}/bin/avdevice-62.dll"
        "$<TARGET_FILE_DIR:appvideoPlayer>/"
)

install(TARGETS appvideoPlayer
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)