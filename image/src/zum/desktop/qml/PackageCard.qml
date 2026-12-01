// A package's card, the same for every source: its icon (PackageIcon.qml)
// beside its name and its description in a line, centered; whether it's
// installed, a badge on the name's line, so that the card is as tall either
// way. Its texts come from the network: shown as plain text. Clicking it
// emits clicked(): the page that shows it opens the package. As a skeleton
// (isSkeleton), while packages load, a Skeleton.qml for each of its parts,
// the icon's and its two lines', where they'd be, as big: the card is as
// tall, and it takes no clicks.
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
    required property string iconSource
    required property bool isInstalled
    property bool isSkeleton: false

    showClickFeedback: !card.isSkeleton
    hoverEnabled: !card.isSkeleton
    Accessible.name: card.name

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        PackageIcon {
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
            visible: !card.isSkeleton
            packageId: card.packageId
            name: card.name
            iconSource: card.iconSource
        }

        // As round as PackageIcon's tile.
        Skeleton {
            objectName: "iconSkeleton"
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
            visible: card.isSkeleton
            radius: width * 0.23
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing / 2

            // The name, elided before the badge.
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                // Empty as a skeleton, but a line tall.
                QQC2.Label {
                    Layout.fillWidth: true
                    text: card.isSkeleton ? "" : card.name
                    textFormat: Text.PlainText
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight

                    Skeleton {
                        objectName: "nameSkeleton"
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.4
                        height: parent.height * 0.7
                        visible: card.isSkeleton
                    }
                }

                Badge {
                    objectName: "installed"
                    visible: card.isInstalled
                    text: KI18n.i18nc("@info:status of an app", "Installed")
                    textColor: Kirigami.Theme.positiveTextColor
                    iconName: "checkmark"
                }
            }

            QQC2.Label {
                Layout.fillWidth: true
                text: card.isSkeleton ? "" : card.description
                textFormat: Text.PlainText
                // Not the skeleton's: as the name's.
                opacity: card.isSkeleton ? 1 : 0.7
                elide: Text.ElideRight

                Skeleton {
                    objectName: "descriptionSkeleton"
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width * 0.8
                    height: parent.height * 0.7
                    visible: card.isSkeleton
                }
            }
        }
    }
}
