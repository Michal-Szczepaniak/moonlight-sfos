project(moonlight-sfos CXX)
cmake_minimum_required(VERSION 3.5)

find_package (Qt5 COMPONENTS Core Network Qml Gui Quick Concurrent OpenGL OpenGLExtensions REQUIRED)

include(FindPkgConfig)
pkg_search_module(SAILFISH sailfishapp REQUIRED)
pkg_search_module(OPENSSL openssl REQUIRED)
pkg_search_module(NEMONOTIFICATIONS nemonotifications-qt5 REQUIRED)
pkg_search_module(GSTREAMER gstreamer-1.0 REQUIRED)
pkg_search_module(GSTREAMER_VIDEO gstreamer-video-1.0 REQUIRED)
pkg_search_module(GSTREAMER_APP gstreamer-app-1.0 REQUIRED)
pkg_search_module(NEMO_GSTREAMER_INTERFACES nemo-gstreamer-interfaces-1.0 REQUIRED)
pkg_search_module(EGL egl REQUIRED)
pkg_search_module(OPENGL_EXTENSIONS Qt5OpenGLExtensions REQUIRED)
pkg_search_module(SDL2 sdl2 REQUIRED)
pkg_search_module(QT5FEEDBACK Qt5Feedback REQUIRED)
pkg_search_module(QT5SENSORS Qt5Sensors REQUIRED)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_subdirectory(src/moonlight-common-c)

FILE(GLOB_RECURSE SRC "src/*.cpp" "src/*.h")
list(FILTER SRC EXCLUDE REGEX "src/(moonlight-common-c)/")
add_executable(moonlight-sfos
    ${SRC}
    $<TARGET_OBJECTS:enet>
    $<TARGET_OBJECTS:moonlight-common-c>
    )
add_executable(wifi-pin helpers/wifi-pin.cpp)

target_compile_definitions(moonlight-sfos PRIVATE
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
target_include_directories(moonlight-sfos PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/moonlight-common-c/src
    ${NEMONOTIFICATIONS_INCLUDE_DIRS}
    ${GSTREAMER_INCLUDE_DIRS}
    ${GSTREAMER_VIDEO_INCLUDE_DIRS}
    ${GSTREAMER_APP_INCLUDE_DIRS}
    ${NEMO_GSTREAMER_INTERFACES_INCLUDE_DIRS}
    ${EGL_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
    ${QT5FEEDBACK_INCLUDE_DIRS}
    ${QT5SENSORS_INCLUDE_DIRS}
    $<BUILD_INTERFACE:
    ${SAILFISH_INCLUDE_DIRS}
>)
target_link_libraries(moonlight-sfos
    Qt5::Quick
    Qt5::Network
    Qt5::Concurrent
    Qt5::OpenGL
    Qt5::OpenGLExtensions
    Threads::Threads
    ${SAILFISH_LDFLAGS}
    ${OPENSSL_LDFLAGS}
    ${NEMONOTIFICATIONS_LDFLAGS}
    ${GSTREAMER_LDFLAGS}
    ${GSTREAMER_VIDEO_LDFLAGS}
    ${GSTREAMER_APP_LDFLAGS}
    ${NEMO_GSTREAMER_INTERFACES_LDFLAGS}
    ${EGL_LDFLAGS}
    ${OPENGL_EXTENSIONS_STATIC_LDFLAGS}
    ${SDL2_LDFLAGS}
    ${QT5FEEDBACK_LDFLAGS}
    ${QT5SENSORS_LDFLAGS}
)

target_compile_options(moonlight-sfos PRIVATE
    ${EGL_CFLAGS_OTHER}
)

install(TARGETS moonlight-sfos
    RUNTIME DESTINATION bin
)
install(TARGETS wifi-pin
    RUNTIME DESTINATION libexec/moonlight-sfos
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE SETUID
)
install(DIRECTORY qml
    DESTINATION share/moonlight-sfos
)
install(DIRECTORY translations
    DESTINATION share/moonlight-sfos
    FILES_MATCHING PATTERN "*.qm"
)
install(FILES moonlight-sfos.desktop
    DESTINATION share/applications
)
install(FILES xpolicy/moonlight-sfos.conf
    DESTINATION /etc/pulse/xpolicy.conf.d
)
install(FILES icons/86x86/moonlight-sfos.png
    DESTINATION share/icons/hicolor/86x86/apps
)
install(FILES icons/108x108/moonlight-sfos.png
    DESTINATION share/icons/hicolor/108x108/apps
)
install(FILES icons/128x128/moonlight-sfos.png
    DESTINATION share/icons/hicolor/128x128/apps
)
install(FILES icons/172x172/moonlight-sfos.png
    DESTINATION share/icons/hicolor/172x172/apps
)

FILE(GLOB TsFiles "translations/*.ts")
add_custom_target(distfiles
    SOURCES
        moonlight-sfos.desktop
        qml/moonlight-sfos.qml
        qml/cover/CoverPage.qml
        qml/pages/Main.qml
        qml/pages/Apps.qml
        qml/pages/Stream.qml
        qml/pages/About.qml
        qml/pages/Settings.qml
        qml/components/CoverGrid.qml
        qml/components/CoverItem.qml
        qml/pages/InputLatency.qml
        qml/dialogs/PairDialog.qml
        rpm/moonlight-sfos.spec
        ${TsFiles})

file(WRITE "${CMAKE_BINARY_DIR}/QtCreatorDeployment.txt"
    "${CMAKE_INSTALL_PREFIX}
${CMAKE_BINARY_DIR}/moonlight-sfos:bin
")

