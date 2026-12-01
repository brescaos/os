// A package's card, the same for every source: its icon (PackageIcon.qml)
// beside its name and its description in a line, centered; whether it's
// installed, a badge on the name's line, so that the card is as tall either
// way. Its texts come from the network: shown as plain text. Clicking it
// emits clicked(): the page that shows it opens the package.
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

    showClickFeedback: true
    Accessible.name: card.name

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        PackageIcon {
            Layout.preferredWidth: Kirigami.Units.iconSizes.large
            Layout.preferredHeight: Kirigami.Units.iconSizes.large
            packageId: card.packageId
            name: card.name
            iconSource: card.iconSource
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
                    textFormat: Text.PlainText
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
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
                text: card.description
                textFormat: Text.PlainText
                opacity: 0.7
                elide: Text.ElideRight
            }
        }
    }
}
