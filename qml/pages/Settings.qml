import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    readonly property var resolutions: [
        { label: qsTr("Native (%1×%2)").arg(Math.max(Screen.width, Screen.height)).arg(Math.min(Screen.width, Screen.height)),
          width: Math.max(Screen.width, Screen.height), height: Math.min(Screen.width, Screen.height) },
        { label: "720p",  width: 1280, height: 720 },
        { label: "1080p", width: 1920, height: 1080 },
        { label: "1440p", width: 2560, height: 1440 },
        { label: "4K",    width: 3840, height: 2160 },
    ]
    readonly property var frameRates: [30, 60, 90, 120]

    function resolutionIndex() {
        for (var i = 0; i < resolutions.length; i++) {
            if (resolutions[i].width === streamingPreferences.width && resolutions[i].height === streamingPreferences.height)
                return i
        }
        return -1
    }

    function resetBitrate() {
        streamingPreferences.bitrateKbps = streamingPreferences.defaultBitrate(streamingPreferences.width, streamingPreferences.height, streamingPreferences.fps)
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width

            PageHeader {
                title: qsTr("Settings")
            }

            SectionHeader {
                text: qsTr("Video")
            }

            ComboBox {
                label: qsTr("Resolution")
                currentIndex: resolutionIndex()

                menu: ContextMenu {
                    Repeater {
                        model: resolutions
                        MenuItem {
                            text: modelData.label
                            onClicked: {
                                streamingPreferences.width = modelData.width
                                streamingPreferences.height = modelData.height
                                resetBitrate()
                            }
                        }
                    }
                }
            }

            ComboBox {
                label: qsTr("Frame rate")
                currentIndex: frameRates.indexOf(streamingPreferences.fps)

                menu: ContextMenu {
                    Repeater {
                        model: frameRates
                        MenuItem {
                            text: qsTr("%1 FPS").arg(modelData)
                            onClicked: {
                                streamingPreferences.fps = modelData
                                resetBitrate()
                            }
                        }
                    }
                }
            }

            Slider {
                id: bitrateSlider
                width: parent.width
                label: qsTr("Bitrate")
                minimumValue: 500
                maximumValue: 150000
                stepSize: 500
                value: streamingPreferences.bitrateKbps
                valueText: qsTr("%1 Mbps").arg((value / 1000).toFixed(1))
                onReleased: streamingPreferences.bitrateKbps = value

                // dragging breaks the value binding, so follow resets explicitly
                Connections {
                    target: streamingPreferences
                    onBitrateKbpsChanged: bitrateSlider.value = streamingPreferences.bitrateKbps
                }
            }

            ComboBox {
                label: qsTr("Video codec")
                currentIndex: streamingPreferences.videoCodec

                menu: ContextMenu {
                    MenuItem {
                        text: qsTr("Automatic")
                        onClicked: streamingPreferences.videoCodec = 0
                    }
                    MenuItem {
                        text: "H.264"
                        onClicked: streamingPreferences.videoCodec = 1
                    }
                    MenuItem {
                        text: "HEVC (H.265)"
                        onClicked: streamingPreferences.videoCodec = 2
                    }
                }
            }

            SectionHeader {
                text: qsTr("Host")
            }

            TextSwitch {
                text: qsTr("Play audio on host")
                checked: streamingPreferences.playAudioOnHost
                onCheckedChanged: streamingPreferences.playAudioOnHost = checked
            }

            TextSwitch {
                text: qsTr("Show stream statistics")
                checked: streamingPreferences.showStats
                onCheckedChanged: streamingPreferences.showStats = checked
            }

            TextSwitch {
                text: qsTr("Native touch")
                description: qsTr("Send touches to the host instead of emulating a mouse")
                checked: streamingPreferences.touchPassthrough
                onCheckedChanged: streamingPreferences.touchPassthrough = checked
            }

            TextSwitch {
                text: qsTr("Trackpad mode")
                description: qsTr("Drag to move the cursor, tap to click, long press and drag to hold the button")
                enabled: !streamingPreferences.touchPassthrough
                checked: streamingPreferences.trackpadMode
                onCheckedChanged: streamingPreferences.trackpadMode = checked
            }

            TextSwitch {
                text: qsTr("Phone rumble")
                description: qsTr("Vibrate the phone when the host sends gamepad rumble")
                checked: streamingPreferences.phoneRumble
                onCheckedChanged: streamingPreferences.phoneRumble = checked
            }

            TextSwitch {
                text: qsTr("Phone gyro")
                description: qsTr("Send the phone's gyroscope and accelerometer as the first gamepad's motion sensors")
                checked: streamingPreferences.phoneMotion
                onCheckedChanged: streamingPreferences.phoneMotion = checked
            }

            SectionHeader {
                text: qsTr("Diagnostics")
            }

            BackgroundItem {
                Label {
                    x: Theme.horizontalPageMargin
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Input diagnostics")
                }
                onClicked: pageStack.push(Qt.resolvedUrl("InputLatency.qml"))
            }
        }

        VerticalScrollDecorator {}
    }
}
