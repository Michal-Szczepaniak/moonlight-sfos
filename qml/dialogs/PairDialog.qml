import QtQuick 2.0
import Sailfish.Silica 1.0

Dialog {
    allowedOrientations: Orientation.All

    Column {
        id: column
        width: parent.width


        DialogHeader {
            id: header
            title: qsTr("Pair")
        }

        TextField {
            id: address
            description: qsTr("IP address")
        }
    }

    onDone: {
        if (result == DialogResult.Accepted) {
            computerModel.addComputer(address.text)
        }
    }
}
