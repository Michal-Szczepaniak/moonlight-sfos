import QtQuick 2.4
import QtGraphicalEffects 1.0
import Sailfish.Silica 1.0

Item {
    id: item

    property alias source: image.source
    property string text
    property string description
    property string fallbackIcon
    property bool running: true
    property bool available: true
    property bool busy
    property var actions: []
    property bool closable
    readonly property bool housekeeping: GridView.view.housekeeping

    readonly property size coverSize: GridView.view.coverSize
    readonly property real coverRadius: Theme.paddingMedium

    signal clicked()
    signal actionTriggered(string action)
    signal closeClicked()

    width: GridView.view.cellWidth
    height: GridView.view.cellHeight

    Item {
        id: cover

        width: item.coverSize.width
        height: item.coverSize.height
        anchors.centerIn: parent

        Rectangle {
            anchors.fill: parent
            radius: item.coverRadius
            color: Theme.rgba(Theme.highlightDimmerColor, Theme.opacityHigh)
        }

        Rectangle {
            id: coverMask

            anchors.fill: parent
            radius: item.coverRadius
            visible: false
        }

        Item {
            anchors.fill: parent
            opacity: !item.available ? Theme.opacityLow : (item.running ? 1.0 : Theme.opacityHigh)

            Behavior on opacity { FadeAnimation {} }

            Column {
                anchors.centerIn: parent
                width: parent.width - 2 * Theme.paddingMedium
                spacing: Theme.paddingMedium
                visible: image.status !== Image.Ready

                HighlightImage {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: item.fallbackIcon
                    highlighted: coverArea.pressed
                }

                Label {
                    width: parent.width
                    text: item.text
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    maximumLineCount: 3
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontSizeSmall
                    color: coverArea.pressed ? Theme.highlightColor : Theme.primaryColor
                }

                Label {
                    width: parent.width
                    text: item.description
                    visible: text !== ""
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: coverArea.pressed ? Theme.secondaryHighlightColor : Theme.secondaryColor
                }
            }

            Image {
                id: image

                anchors.fill: parent
                fillMode: Image.PreserveAspectCrop
                sourceSize.width: width
                sourceSize.height: height
                asynchronous: true
                smooth: true
                visible: false
            }

            OpacityMask {
                anchors.fill: parent
                source: image
                maskSource: coverMask
                visible: image.status === Image.Ready
            }
        }

        MouseArea {
            id: coverArea

            anchors.fill: parent
            enabled: item.enabled && !item.busy
            onClicked: {
                if (item.housekeeping) {
                    item.GridView.view.housekeeping = false
                } else {
                    item.clicked()
                }
            }
            onPressAndHold: {
                if (item.closable) {
                    item.GridView.view.housekeeping = true
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: item.coverRadius
            color: Theme.highlightBackgroundColor
            opacity: item.busy ? Theme.opacityLow : (coverArea.pressed ? Theme.highlightBackgroundOpacity : 0)
        }

        BusyIndicator {
            anchors.centerIn: parent
            scale: parent.width / Theme.coverSizeLarge.width
            size: BusyIndicatorSize.Large
            running: item.busy
        }

        Item {
            id: actionBar

            width: parent.width
            height: Math.min(Theme.itemSizeSmall, Math.round(parent.width / 2))
            anchors.bottom: parent.bottom
            visible: item.actions.length > 0 && !item.housekeeping

            Rectangle {
                anchors.fill: parent
                radius: item.coverRadius

                gradient: Gradient {
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 1.5; color: Theme.highlightDimmerColor }
                }
            }

            Row {
                anchors.fill: parent

                Repeater {
                    model: item.actions

                    delegate: MouseArea {
                        id: actionArea

                        width: actionBar.width / item.actions.length
                        height: actionBar.height
                        enabled: item.enabled && !item.busy

                        Rectangle {
                            anchors.fill: parent
                            radius: item.coverRadius
                            color: Theme.highlightBackgroundColor
                            opacity: Theme.highlightBackgroundOpacity
                            visible: actionArea.pressed && actionArea.containsMouse
                        }

                        Image {
                            anchors.centerIn: parent
                            width: Theme.iconSizeSmall
                            height: width
                            sourceSize.width: width
                            sourceSize.height: width
                            source: actionArea.pressed && actionArea.containsMouse
                                    ? modelData.iconSource + "?" + Theme.highlightColor
                                    : modelData.iconSource
                        }

                        onClicked: item.actionTriggered(modelData.action)
                    }
                }
            }
        }
    }

    Rectangle {
        anchors {
            verticalCenter: cover.bottom
            horizontalCenter: cover.horizontalCenter
        }
        width: Theme.iconSizeMedium
        height: width
        radius: width / 2
        color: Theme.colorScheme === Theme.LightOnDark
               ? (closeArea.pressed ? Theme.highlightColor : Theme.primaryColor)
               : (closeArea.pressed ? Theme.highlightDimmerColor : Theme.highlightBackgroundColor)
        opacity: closeArea.enabled ? 1.0 : 0.0

        Behavior on opacity { FadeAnimation {} }

        Image {
            anchors.centerIn: parent
            source: "image://theme/icon-close-app?" + (Theme.colorScheme === Theme.LightOnDark
                    ? (closeArea.pressed ? Theme.highlightDimmerColor : Theme.highlightBackgroundColor)
                    : (closeArea.pressed ? Theme.darkSecondaryColor : Theme.lightPrimaryColor))
        }

        MouseArea {
            id: closeArea

            anchors {
                fill: parent
                margins: -Theme.paddingSmall
            }
            enabled: item.housekeeping && item.closable
            onClicked: item.closeClicked()
        }
    }
}
