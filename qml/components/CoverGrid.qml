import QtQuick 2.4
import Sailfish.Silica 1.0

SilicaGridView {
    id: grid

    property bool housekeeping

    readonly property bool largeScreen: Screen.sizeCategory >= Screen.Large
    readonly property real coverSpacing: Math.floor(largeScreen ? Theme.paddingLarge * 3.333 : Theme.paddingLarge)
    readonly property real availableWidth: width - 2 * Theme.paddingLarge + coverSpacing
    readonly property int largeColumns: Math.floor(availableWidth / (Theme.coverSizeLarge.width + coverSpacing))
    readonly property int smallColumns: Math.floor(availableWidth / (Theme.coverSizeSmall.width + coverSpacing))
    readonly property bool useLargeCovers: largeColumns >= 2
    readonly property int columns: Math.max(1, useLargeCovers ? largeColumns : smallColumns)
    readonly property size coverSize: useLargeCovers ? Theme.coverSizeLarge : Theme.coverSizeSmall

    cellWidth: Math.floor(width / columns)
    cellHeight: coverSize.height + coverSpacing

    VerticalScrollDecorator {}
}
