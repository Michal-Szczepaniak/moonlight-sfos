import QtQuick 2.0
import Sailfish.Silica 1.0

CoverBackground {
    id: cover

    readonly property bool streaming: session.streaming

    Image {
        anchors.fill: parent
        source: cover.streaming ? appModel.boxArt(session.appId) : ""
        fillMode: Image.PreserveAspectCrop
        sourceSize.width: width
        sourceSize.height: height
        asynchronous: true
        visible: status === Image.Ready
        opacity: Theme.opacityHigh
    }

    CoverPlaceholder {
        visible: !cover.streaming
        text: qsTr("Moonlight")
        icon.source: "/usr/share/icons/hicolor/86x86/apps/moonlight-sfos.png"
    }

    Column {
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: Theme.paddingLarge
            bottomMargin: Theme.itemSizeSmall + Theme.paddingMedium
        }
        spacing: Theme.paddingSmall
        visible: cover.streaming

        Label {
            width: parent.width
            text: session.appName
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.pixelSize: Theme.fontSizeMedium
            color: Theme.primaryColor
        }

        Label {
            width: parent.width
            text: qsTr("Streaming")
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.highlightColor
        }
    }

    CoverActionList {
        enabled: cover.streaming

        CoverAction {
            iconSource: "image://theme/icon-cover-cancel"
            onTriggered: session.requestStop()
        }
    }
}
