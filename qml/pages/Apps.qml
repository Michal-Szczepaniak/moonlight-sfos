import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    allowedOrientations: Orientation.All

    property int computer
    property string launchingApp

    function leaveIfOffline() {
        if (appModel.computerOffline && status === PageStatus.Active && !pageStack.busy) {
            pageStack.pop()
        }
    }

    onStatusChanged: if (status === PageStatus.Active) {
                         appModel.computerIndex = computer
                         computerModel.pollComputers()
                         leaveIfOffline()
                     }

    Connections {
        target: appModel
        onComputerOfflineChanged: leaveIfOffline()
    }

    Connections {
        target: pageStack
        onBusyChanged: leaveIfOffline()
    }

    Notice {
        id: errorNotice
        duration: 5000
    }

    Connections {
        target: session
        onSessionStarted: {
            if (page.status === PageStatus.Active) {
                pageStack.push(Qt.resolvedUrl("Stream.qml"), { appName: launchingApp })
            }
            launchingApp = ""
        }
        onError: {
            launchingApp = ""
            errorNotice.text = message
            errorNotice.show()
        }
    }

    CoverGrid {
        anchors.fill: parent

        header: PageHeader {
            title: qsTr("Apps")
        }

        model: appModel

        delegate: CoverItem {
            enabled: launchingApp === ""
            busy: launchingApp === name
            source: boxArt
            fallbackIcon: "image://theme/icon-m-game-controller"
            text: name
            running: model.running
            actions: model.running
                     ? [{ action: "quit", iconSource: "image://theme/icon-cover-cancel" }]
                     : []

            onActionTriggered: {
                if (action === "quit") {
                    session.quitApp(computer, appId)
                }
            }

            onClicked: {
                launchingApp = name
                session.startApp(computer, appId)
            }
        }
    }
}
