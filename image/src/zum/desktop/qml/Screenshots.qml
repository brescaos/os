// An app's screenshots, in a row that scrolls sideways, all as tall, each as
// wide as its proportions make it, never cropped or stretched, the first at
// the content's left edge. While they're unknown, and each until its image
// arrives, a 16:9 skeleton in its place (Skeleton.qml). One
// that can't be downloaded hides; with none, the whole row.
pragma ComponentBehavior: Bound

import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: screenshots

    required property bool isLoading
    required property list<url> urls

    // How many skeletons show while it isn't known how many there are.
    readonly property int skeletonCount: 3

    objectName: "screenshots"
    implicitHeight: Kirigami.Units.gridUnit * 12
    visible: screenshots.isLoading || screenshots.urls.length > 0

    Row {
        visible: screenshots.isLoading
        height: parent.height
        spacing: Kirigami.Units.largeSpacing

        Repeater {
            model: screenshots.skeletonCount
            delegate: Skeleton {
                height: parent.height
                width: height * 16 / 9
            }
        }
    }

    ListView {
        anchors.fill: parent
        visible: !screenshots.isLoading
        orientation: ListView.Horizontal
        spacing: Kirigami.Units.largeSpacing
        clip: true
        model: screenshots.urls
        delegate: Item {
            id: screenshot

            required property url modelData

            // Width over height: the downloaded image's (its sourceSize,
            // which doesn't follow the size it's given), else 16:9.
            readonly property real aspectRatio: image.status === Image.Ready && image.sourceSize.height > 0
                ? image.sourceSize.width / image.sourceSize.height : 16 / 9

            height: ListView.view.height
            // Exactly as wide as the image at the row's height, so the row
            // starts at the left with only the spacing between them.
            width: image.status === Image.Error ? 0 : height * screenshot.aspectRatio
            visible: image.status !== Image.Error

            Skeleton {
                anchors.fill: parent
                visible: image.status !== Image.Ready
            }

            Image {
                id: image
                anchors.fill: parent
                source: screenshot.modelData
                asynchronous: true
            }
        }
    }
}
