import QtQuick 2.0
import Sailfish.Silica 1.0
import com.verdanditeam.moonlight 1.0

Page {
    id: page

    allowedOrientations: Orientation.All

    Timer {
        id: pollTimer
        interval: 3000
        repeat: true
        running: Qt.application.active && pageStack.depth < 3
        onTriggered: computerModel.pollComputers()
    }

    SilicaFlickable {
        anchors.fill: parent
        flickableDirection: Flickable.VerticalFlick

        PullDownMenu {
            MenuItem {
                text: qsTr("About")
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("About.qml"))
                }
            }

            MenuItem {
                text: qsTr("Settings")
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("Settings.qml"))
                }
            }

            MenuItem {
                text: qsTr("Pair")
                onClicked: {
                    pageStack.push(Qt.resolvedUrl("../dialogs/PairDialog.qml"))
                }
            }
        }

        PageHeader {
            id: header
            title: qsTr("Computers")
        }

        SilicaListView {
            anchors {
                left: parent.left
                right: parent.right
                bottom: parent.bottom
                top: header.bottom
            }

            model: computerModel

            delegate: ListItem {
                contentHeight: listItemColumn.height + Theme.paddingLarge*2

                Column {
                    id: listItemColumn
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width

                    DetailItem {
                        label: name
                        value: address
                    }

                    DetailItem {
                        label: paired === ComputerModel.PairStatusPaired ? qsTr("Paired") : qsTr("Not paired")
                        value: status === ComputerModel.StatusOnline ? qsTr("Online") : qsTr("Offline")
                    }
                }

                onClicked: {
                    if (status !== ComputerModel.StatusOnline) return;

                    if (paired === ComputerModel.PairStatusPaired) {
                        pageStack.push(Qt.resolvedUrl("Apps.qml"), {computer: index})
                    } else if (paired === ComputerModel.PairStatusNotPaired) {
                        computerModel.pair(index)
                    }
                }
            }
        }
    }
}
