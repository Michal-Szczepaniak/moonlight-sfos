import QtQuick 2.0
import Sailfish.Silica 1.0
import Nemo.KeepAlive 1.2
import com.verdanditeam.moonlight 1.0

Page {
    id: page

    property string appName
    property bool streamRequested: false
    property bool connected: false

    DisplayBlanking {
        preventBlanking: page.connected
    }

    KeepAlive {
        enabled: page.connected
    }

    allowedOrientations: Orientation.LandscapeMask
    backNavigation: !connected

    onStatusChanged: {
        if (status === PageStatus.Active && !streamRequested) {
            streamRequested = true
            session.startStream(player)
        } else if (status === PageStatus.Deactivating) {
            session.stopStream()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    Player {
        id: player
        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }
        height: Screen.width
    }

    MultiPointTouchArea {
        id: touchArea

        readonly property bool trackpad: streamingPreferences.trackpadMode
        property real trackpadSensitivity: 1.0
        property bool moving: false
        property real lastX
        property real lastY
        property real remainderX
        property real remainderY
        property int primaryPointId: -1
        property real pressX
        property real pressY
        property bool dragging: false
        property bool leftClickCancelled: false
        property int secondaryPointId: -1
        property real secondaryPressX
        property real secondaryPressY
        property real lastScrollY
        property bool scrolling: false
        property real scrollUnitsPerPixel: 3
        property bool keyboardGestureTriggered: false

        function isAtOppositeEdges(firstX, secondX) {
            var leftEdge = Theme.itemSizeSmall
            var rightEdge = width - Theme.itemSizeSmall
            return (firstX < leftEdge && secondX > rightEdge)
                || (secondX < leftEdge && firstX > rightEdge)
        }

        function sendNativeTouches(touchPoints, sendTouch) {
            var area = player.videoArea
            if (area.width <= 0 || area.height <= 0) {
                return
            }

            for (var i = 0; i < touchPoints.length; i++) {
                var point = touchPoints[i]
                var x = Math.max(0, Math.min((point.x - area.x) / area.width, 1))
                var y = Math.max(0, Math.min((point.y - area.y) / area.height, 1))
                sendTouch(point.pointId, x, y)
            }
        }

        function sendPosition(point) {
            var area = player.videoArea
            if (area.width <= 0 || area.height <= 0) {
                return
            }

            var x = Math.max(0, Math.min(point.x - area.x, area.width))
            var y = Math.max(0, Math.min(point.y - area.y, area.height))
            session.sendMousePosition(x, y, area.width, area.height)
        }

        function click(button) {
            session.sendMouseButton(button, true)
            session.sendMouseButton(button, false)
        }

        function isPastDragThreshold(point, startX, startY) {
            return Math.abs(point.x - startX) > Theme.startDragDistance
                || Math.abs(point.y - startY) > Theme.startDragDistance
        }

        function wholePart(value) {
            return value < 0 ? Math.ceil(value) : Math.floor(value)
        }

        function sendRelative(deltaX, deltaY) {
            remainderX += deltaX * trackpadSensitivity
            remainderY += deltaY * trackpadSensitivity
            var moveX = wholePart(remainderX)
            var moveY = wholePart(remainderY)
            remainderX -= moveX
            remainderY -= moveY
            if (moveX !== 0 || moveY !== 0) {
                session.sendMouseMove(moveX, moveY)
            }
        }

        function moveTrackpad(point) {
            if (!moving && isPastDragThreshold(point, pressX, pressY)) {
                moving = true
                longPressTimer.stop()
                if (!dragging) {
                    leftClickCancelled = true
                }
                lastX = point.x
                lastY = point.y
            }

            if (moving) {
                if (secondaryPointId === -1) {
                    sendRelative(point.x - lastX, point.y - lastY)
                }
                lastX = point.x
                lastY = point.y
            }
        }

        function movePrimary(point) {
            if (trackpad) {
                moveTrackpad(point)
                return
            }

            if (!dragging && !leftClickCancelled && secondaryPointId === -1
                    && isPastDragThreshold(point, pressX, pressY)) {
                dragging = true
                session.sendMouseButton(Qt.LeftButton, true)
            }

            if (dragging) {
                sendPosition(point)
            }
        }

        function moveSecondary(point) {
            if (keyboardGestureTriggered) {
                return
            }

            if (!scrolling && !dragging && isPastDragThreshold(point, secondaryPressX, secondaryPressY)) {
                scrolling = true
                leftClickCancelled = true
                lastScrollY = point.y
            }

            if (scrolling) {
                session.sendScroll(Math.round((point.y - lastScrollY) * scrollUnitsPerPixel))
                lastScrollY = point.y
            }
        }

        anchors.fill: player
        maximumTouchPoints: 5

        onPressed: {
            if (streamingPreferences.touchPassthrough) {
                sendNativeTouches(touchPoints, session.sendTouchDown)
                return
            }

            for (var i = 0; i < touchPoints.length; i++) {
                var point = touchPoints[i]
                if (primaryPointId === -1) {
                    primaryPointId = point.pointId
                    pressX = point.x
                    pressY = point.y
                    dragging = false
                    leftClickCancelled = false
                    keyboardGestureTriggered = false
                    if (trackpad) {
                        moving = false
                        remainderX = 0
                        remainderY = 0
                        longPressTimer.restart()
                    } else {
                        sendPosition(point)
                    }
                } else if (secondaryPointId === -1) {
                    longPressTimer.stop()
                    secondaryPointId = point.pointId
                    secondaryPressX = point.x
                    secondaryPressY = point.y
                    scrolling = false

                    if (!dragging && isAtOppositeEdges(pressX, point.x)) {
                        keyboardGestureTriggered = true
                        leftClickCancelled = true
                        toggleKeyboard()
                    }
                }
            }
        }

        onUpdated: {
            if (streamingPreferences.touchPassthrough) {
                sendNativeTouches(touchPoints, session.sendTouchMove)
                return
            }

            for (var i = 0; i < touchPoints.length; i++) {
                var point = touchPoints[i]
                if (point.pointId === primaryPointId) {
                    movePrimary(point)
                } else if (point.pointId === secondaryPointId) {
                    moveSecondary(point)
                }
            }
        }

        onReleased: {
            if (streamingPreferences.touchPassthrough) {
                sendNativeTouches(touchPoints, session.sendTouchUp)
                return
            }

            for (var i = 0; i < touchPoints.length; i++) {
                var point = touchPoints[i]
                if (point.pointId === primaryPointId) {
                    longPressTimer.stop()
                    if (dragging) {
                        session.sendMouseButton(Qt.LeftButton, false)
                    } else if (!leftClickCancelled) {
                        click(Qt.LeftButton)
                    }
                    primaryPointId = -1
                } else if (point.pointId === secondaryPointId) {
                    if (!scrolling && !dragging && !keyboardGestureTriggered) {
                        click(Qt.RightButton)
                        leftClickCancelled = true
                    }
                    secondaryPointId = -1
                    scrolling = false
                }
            }
        }

        onCanceled: {
            if (streamingPreferences.touchPassthrough) {
                session.sendTouchCancelAll()
                return
            }

            longPressTimer.stop()
            if (dragging) {
                session.sendMouseButton(Qt.LeftButton, false)
            }
            dragging = false
            primaryPointId = -1
            secondaryPointId = -1
            scrolling = false
        }

        onTouchUpdated: {
            if (touchPoints.length >= 4 && !pageStack.busy) {
                pageStack.pop()
            }
        }

        Timer {
            id: longPressTimer

            interval: 500
            onTriggered: {
                if (touchArea.primaryPointId !== -1 && !touchArea.dragging && !touchArea.leftClickCancelled
                        && touchArea.secondaryPointId === -1) {
                    touchArea.dragging = true
                    session.sendMouseButton(Qt.LeftButton, true)
                }
            }
        }
    }

    Gamepads {
        id: gamepads
        phoneRumble: streamingPreferences.phoneRumble
        phoneMotion: streamingPreferences.phoneMotion
    }

    Component.onCompleted: gamepads.session = session

    function toggleKeyboard() {
        if (keyboardInput.activeFocus) {
            keyboardInput.focus = false
            Qt.inputMethod.hide()
        } else {
            keyboardInput.forceActiveFocus()
            Qt.inputMethod.show()
        }
    }

    TextInput {
        id: keyboardInput
        width: 1
        height: 1
        opacity: 0
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase

        onTextChanged: {
            if (text.length > 0) {
                session.sendText(text)
                text = ""
            }
        }

        Keys.onPressed: {
            session.sendKey(event.key, true)
            session.sendKey(event.key, false)
        }
    }

    Notice {
        id: exitNotice
        duration: 5000
        text: qsTr("Tap with four fingers to exit the stream\nTouch both side edges to toggle the keyboard")
    }

    Rectangle {
        anchors {
            top: parent.top
            left: parent.left
            margins: Theme.paddingMedium
        }
        width: statsLabel.width + 2 * Theme.paddingSmall
        height: statsLabel.height + 2 * Theme.paddingSmall
        color: Qt.rgba(0, 0, 0, 0.5)
        visible: connected && streamingPreferences.showStats

        Label {
            id: statsLabel
            anchors.centerIn: parent
            font.pixelSize: Theme.fontSizeTiny
            text: qsTr("%1\n%2\n%3 FPS · %4 Mbps\nDropped frames: %5\nRTT: %6 ± %7 ms\nAudio queue: %8 ms received · %9 ms decoding")
                .arg(session.videoFormat)
                .arg(session.audioFormat)
                .arg(session.incomingFps)
                .arg(session.bitrateMbps.toFixed(1))
                .arg(session.networkDroppedFrames)
                .arg(session.rtt)
                .arg(session.rttVariance)
                .arg(session.audioPendingMs)
                .arg(session.audioQueuedMs)
        }
    }

    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingLarge
        visible: !connected

        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            size: BusyIndicatorSize.Large
            running: parent.visible
        }

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: Theme.highlightColor
            text: qsTr("Connecting to %1…").arg(appName)
        }
    }

    Connections {
        target: session
        onStreamStarted: {
            connected = true
            exitNotice.show()
        }
        onStreamStopped: page.leave()
        onStopRequested: page.leave()
        onError: page.leave()
    }

    property bool leaving: false

    function leave() {
        leaving = true
        leaveWhenIdle()
    }

    function leaveWhenIdle() {
        if (leaving && pageStack.currentPage === page && !pageStack.busy) {
            leaving = false
            pageStack.pop()
        }
    }

    Connections {
        target: pageStack
        onBusyChanged: page.leaveWhenIdle()
    }
}
