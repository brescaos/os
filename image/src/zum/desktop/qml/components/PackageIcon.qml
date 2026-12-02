// A package's icon, as big as it's made: its source's, an image's URL or a
// name in the icon theme, or, where it has none (Homebrew's) or the theme
// doesn't have it, a tile made from its id: its color one of 32 hues, the
// same for an id wherever it shows, its name's initial and a terminal's mark.
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Item {
    id: icon

    required property string packageId
    required property string name
    required property string iconSource

    // 32 hues evenly spaced in OKLCH from 0°, lightness 0.7, chroma 0.11.
    readonly property list<color> tileColors: [
        "#d6809c", "#d9818d", "#da827f", "#da8471", "#d78863", "#d28c58", "#cc914e", "#c39648",
        "#b99b46", "#ada049", "#9fa550", "#90aa5a", "#80ae67", "#6fb175", "#5db383", "#4cb492",
        "#3bb5a1", "#2fb4af", "#2bb2bc", "#33b0c8", "#42acd2", "#52a9da", "#63a4df", "#749fe3",
        "#849be3", "#9396e1", "#a091dd", "#ad8dd6", "#b889cd", "#c286c3", "#ca83b7", "#d181aa",
    ]

    function tileColor(id) {
        let hash = 0;
        for (let i = 0; i < id.length; ++i) {
            hash = (hash * 31 + id.charCodeAt(i)) >>> 0;
        }
        return tileColors[hash % tileColors.length];
    }

    Kirigami.Icon {
        id: image

        // valid only says there's a source: a name the theme doesn't have is
        // valid too, and its status Error.
        readonly property bool isFound: image.valid && image.status !== Kirigami.Icon.Error

        anchors.fill: parent
        visible: image.isFound
        source: icon.iconSource
        // Nothing where it isn't found: the tile instead.
        fallback: ""
    }

    Rectangle {
        objectName: "tile"
        anchors.fill: parent
        visible: !image.isFound
        radius: width * 0.23
        color: icon.tileColor(icon.packageId)

        // Dark on every tile: they're all as light.
        QQC2.Label {
            anchors.centerIn: parent
            text: icon.name.charAt(0).toUpperCase()
            color: "#232629"
            font.family: Kirigami.Theme.fixedWidthFont.family
            font.weight: Font.DemiBold
            font.pixelSize: parent.height * 0.45
        }

        Image {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: parent.width * 0.08
            width: parent.width * 0.25
            height: width
            sourceSize: Qt.size(width, height)
            source: Qt.resolvedUrl("../images/tool-mark.svg")
        }
    }
}
