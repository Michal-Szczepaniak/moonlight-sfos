import QtQuick 2.0
import Sailfish.Silica 1.0
import com.verdanditeam.moonlight 1.0

Page {
    id: page

    readonly property int flashCount: 10
    readonly property int flashInterval: 1000
    readonly property int flashDuration: 100

    property bool running: false
    property bool lit: false
    property int countdown: 0
    property var flashTimes: []
    property var pressTimes: []
    property var offsets: []

    allowedOrientations: Orientation.All

    function start() {
        flashTimes = []
        pressTimes = []
        offsets = []
        running = true
        inputSink.forceActiveFocus()
        countdown = 3
        countdownTimer.start()
    }

    function registerPress() {
        if (running) {
            pressTimes.push(Date.now())
        }
    }

    function finish() {
        running = false
        var result = []
        var used = []
        for (var i = 0; i < flashTimes.length; i++) {
            var best = -1
            for (var j = 0; j < pressTimes.length; j++) {
                var delta = pressTimes[j] - flashTimes[i]
                if (used.indexOf(j) < 0 && Math.abs(delta) < flashInterval / 2
                        && (best < 0 || Math.abs(delta) < Math.abs(pressTimes[best] - flashTimes[i]))) {
                    best = j
                }
            }
            if (best >= 0) {
                used.push(best)
                result.push(pressTimes[best] - flashTimes[i])
            }
        }
        offsets = result
    }

    function average() {
        var sum = 0
        for (var i = 0; i < offsets.length; i++) {
            sum += offsets[i]
        }
        return Math.round(sum / offsets.length)
    }

    function median() {
        var sorted = offsets.slice().sort(function(a, b) { return a - b })
        var middle = Math.floor(sorted.length / 2)
        return sorted.length % 2 ? sorted[middle] : Math.round((sorted[middle - 1] + sorted[middle]) / 2)
    }

    Gamepads {
        id: gamepads
        phoneRumble: streamingPreferences.phoneRumble
        onButtonPressed: registerPress()
    }

    Timer {
        id: countdownTimer
        interval: flashInterval
        repeat: true
        onTriggered: {
            countdown--
            if (countdown === 0) {
                stop()
                flashTimer.start()
            }
        }
    }

    Timer {
        id: flashTimer
        interval: flashInterval
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            if (flashTimes.length >= flashCount) {
                stop()
                finishTimer.start()
                return
            }
            lit = true
            flashTimes.push(Date.now())
            offTimer.restart()
        }
    }

    Timer {
        id: offTimer
        interval: flashDuration
        onTriggered: lit = false
    }

    Timer {
        id: finishTimer
        interval: flashInterval / 2
        onTriggered: finish()
    }

    Item {
        id: inputSink
        focus: true
        Keys.onPressed: {
            if (!event.isAutoRepeat) {
                registerPress()
            }
            event.accepted = true
        }
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height
        interactive: !running

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: qsTr("Input latency")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                wrapMode: Text.Wrap
                color: Theme.highlightColor
                text: qsTr("The square flashes once a second for %1 seconds. Press a button on your gamepad or keyboard, or tap the square, in sync with each flash.").arg(flashCount)
            }

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(page.width, page.height) / 2
                height: width
                color: lit ? "white" : "black"
                border.color: Theme.secondaryColor
                border.width: 2

                Label {
                    anchors.centerIn: parent
                    visible: countdown > 0
                    text: countdown
                    color: "white"
                    font.pixelSize: parent.height / 2
                }

                MouseArea {
                    anchors.fill: parent
                    onPressed: registerPress()
                }
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: running ? qsTr("Running…") : qsTr("Start")
                enabled: !running
                onClicked: start()
            }

            DetailItem {
                visible: !running && offsets.length > 0
                label: qsTr("Matched presses")
                value: qsTr("%1 / %2").arg(offsets.length).arg(flashCount)
            }

            DetailItem {
                visible: !running && offsets.length > 0
                label: qsTr("Average")
                value: offsets.length > 0 ? qsTr("%1 ms").arg(average()) : ""
            }

            DetailItem {
                visible: !running && offsets.length > 0
                label: qsTr("Median")
                value: offsets.length > 0 ? qsTr("%1 ms").arg(median()) : ""
            }

            DetailItem {
                visible: !running && offsets.length > 0
                label: qsTr("Range")
                value: offsets.length > 0
                       ? qsTr("%1 – %2 ms").arg(Math.min.apply(null, offsets)).arg(Math.max.apply(null, offsets))
                       : ""
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: !running && flashTimes.length > 0 && offsets.length === 0
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
                text: qsTr("No presses registered")
            }

            SectionHeader {
                text: qsTr("Haptics")
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Test rumble")
                enabled: !running
                onClicked: rumbleResult.text = gamepads.testRumble()
            }

            Label {
                id: rumbleResult
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * Theme.horizontalPageMargin
                visible: text.length > 0
                wrapMode: Text.Wrap
                color: Theme.secondaryHighlightColor
            }
        }
    }
}
