// A package's card, the same for every source: its icon, or a tile made from
// its id where its source has none (Homebrew's), beside its name and its
// description in a line, centered; whether it's installed, a badge on the
// name's line, so that the card is as tall either way.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

Kirigami.AbstractCard {
    id: card

    required property string packageId
    required property string name
    required property string description
    required property url iconSource
    required property bool isInstalled

    // 32 hues evenly spaced in OKLCH from 0°, lightness 0.7, chroma 0.11: a
    // tile's color, the same for an id wherever it shows.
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

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
            visible: card.iconSource.toString() !== ""
            source: card.iconSource
        }

        Rectangle {
            objectName: "tile"
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
            visible: card.iconSource.toString() === ""
            radius: width * 0.23
            color: card.tileColor(card.packageId)

            // Dark on every tile: they're all as light.
            QQC2.Label {
                anchors.centerIn: parent
                text: card.name.charAt(0).toUpperCase()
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
                source: Qt.resolvedUrl("tool-mark.svg")
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing / 2

            // The name, elided before the badge.
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                QQC2.Label {
                    Layout.fillWidth: true
                    text: card.name
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }

                // A soft green badge with a check: the card's background tinted
                // with the color scheme's green, the check and the text green.
                // Shorter than the name's line, which it doesn't make taller,
                // so that it doesn't touch the description.
                Rectangle {
                    objectName: "installed"
                    visible: card.isInstalled
                    implicitWidth: installedRow.implicitWidth + Kirigami.Units.largeSpacing * 2
                    implicitHeight: installedRow.implicitHeight + Kirigami.Units.smallSpacing / 2
                    radius: height / 2
                    color: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, Kirigami.Theme.positiveTextColor, 0.15)

                    RowLayout {
                        id: installedRow
                        anchors.centerIn: parent
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Icon {
                            Layout.preferredWidth: Kirigami.Units.iconSizes.sizeForLabels
                            Layout.preferredHeight: Kirigami.Units.iconSizes.sizeForLabels
                            source: "checkmark"
                            color: Kirigami.Theme.positiveTextColor
                            isMask: true
                        }

                        QQC2.Label {
                            text: KI18n.i18nc("@info:status of an app", "Installed")
                            color: Kirigami.Theme.positiveTextColor
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            font.weight: Font.DemiBold
                        }
                    }
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                text: card.description
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
    }
}
