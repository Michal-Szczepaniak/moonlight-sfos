import QtQuick 2.0
import Sailfish.Silica 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    property int computer
    property string launchingApp

    onStatusChanged: if (status === PageStatus.Active) {
                         appModel.computerIndex = computer
                     }

    BusyIndicator {
        anchors.centerIn: parent
        size: BusyIndicatorSize.Large
        running: launchingApp !== ""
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

    SilicaFlickable {
        anchors.fill: parent
        flickableDirection: Flickable.VerticalFlick

        PageHeader {
            id: header
            title: qsTr("Apps")
        }

        SilicaListView {
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                top: header.bottom
            }

            model: appModel

            delegate: ListItem {
                enabled: launchingApp === ""

                DetailItem {
                    anchors.verticalCenter: parent.verticalCenter
                    label: name
                    value: running ? qsTr("Running") : qsTr("Not running")
                }

                menu: ContextMenu {
                    MenuItem {
                        text: qsTr("Quit")
                        enabled: running
                        onClicked: session.quitApp(computer, appId)
                    }
                }

                onClicked: {
                    launchingApp = name
                    session.startApp(computer, appId)
                }
            }
        }
    }
}
