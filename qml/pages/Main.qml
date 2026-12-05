import QtQuick 2.0
import Sailfish.Silica 1.0
import "../components"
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

    onStatusChanged: {
        if (status === PageStatus.Active) {
            computerModel.pollComputers()
        } else {
            computerGrid.housekeeping = false
        }
    }

    RemorsePopup {
        id: removeRemorse
    }

    Notice {
        id: wakeNotice
        duration: 3000
    }

    CoverGrid {
        id: computerGrid

        anchors.fill: parent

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

        header: PageHeader {
            title: qsTr("Computers")
        }

        model: computerModel

        delegate: CoverItem {
            fallbackIcon: "image://theme/icon-l-computer"
            text: name
            description: (status === ComputerModel.StatusOnline ? qsTr("Online") : qsTr("Offline"))
                         + "\n"
                         + (paired === ComputerModel.PairStatusPaired ? qsTr("Paired") : qsTr("Not paired"))
            available: status === ComputerModel.StatusOnline
            running: paired === ComputerModel.PairStatusPaired
            closable: true

            onCloseClicked: {
                var removedIndex = index
                computerGrid.housekeeping = false
                removeRemorse.execute(qsTr("Removing %1").arg(name), function() {
                    computerModel.removeComputer(removedIndex)
                })
            }

            onClicked: {
                if (status !== ComputerModel.StatusOnline) {
                    if (canWake) {
                        computerModel.wake(index)
                        wakeNotice.text = qsTr("Waking %1").arg(name)
                        wakeNotice.show()
                    }
                    return
                }

                if (paired === ComputerModel.PairStatusPaired) {
                    pageStack.push(Qt.resolvedUrl("Apps.qml"), {computer: index})
                } else if (paired === ComputerModel.PairStatusNotPaired) {
                    computerModel.pair(index)
                }
            }
        }
    }
}
