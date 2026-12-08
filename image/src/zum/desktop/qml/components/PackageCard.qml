// A package's card, the same for every source: its icon (PackageIcon.qml)
// beside its name and its description in a line, centered; whether it's
// installed, a badge on the name's line, or, while its install or uninstall
// is queued (TaskQueue), that task's state and percent in its place, the name
// eliding before the badge, so that the card is as tall either way. Its texts
// come from the network: shown as plain text. Clicking it emits clicked():
// the page that shows it opens the package. As a skeleton (isSkeleton), while
// packages load, a Skeleton.qml for each of its parts, the icon's and its two
// lines', where they'd be, as big: the card is as tall, and it takes no
// clicks.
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
    // Its install or uninstall is waiting or running (TaskQueue).
    required property bool isQueued
    // Its task's TaskQueue.Action, and whether it runs (its zum said its first
    // phase); while it's queued.
    required property int taskAction
    required property bool isTaskRunning
    // 0 to 100; -1 while it's unknown.
    required property int taskPercent
    property bool isSkeleton: false

    showClickFeedback: !card.isSkeleton
    hoverEnabled: !card.isSkeleton
    Accessible.name: card.name

    // Its task's state, and its percent once zum says one.
    function taskStateText() {
        if (!card.isTaskRunning) {
            return KI18n.i18nc("@info a queued task's state", "Waiting");
        }
        const isInstall = card.taskAction === TaskQueue.Install;
        if (card.taskPercent < 0) {
            return isInstall ? KI18n.i18nc("@info a queued task's state", "Installing")
                             : KI18n.i18nc("@info a queued task's state", "Uninstalling");
        }
        return isInstall ? KI18n.i18nc("@info a queued task's state and percent, %1 is from 0 to 100", "Installing %1%", card.taskPercent)
                         : KI18n.i18nc("@info a queued task's state and percent, %1 is from 0 to 100", "Uninstalling %1%", card.taskPercent);
    }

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
                id: nameRow
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                // Empty as a skeleton, but a line tall.
                QQC2.Label {
                    Layout.fillWidth: true
                    objectName: "name"
                    // Whatever the badge leaves, but at least a few letters: below that, the badge elides too.
                    Layout.preferredWidth: 0
                    Layout.minimumWidth: Kirigami.Units.gridUnit * 3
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
                    // As wide as its text, and narrower (its text eliding) only once the
                    // name is at its minimum: fillWidth, else the layout never shrinks it.
                    Layout.fillWidth: true
                    Layout.maximumWidth: implicitWidth
                    visible: card.isInstalled && !card.isQueued
                    text: KI18n.i18nc("@info:status of an app", "Installed")
                    textColor: Kirigami.Theme.positiveTextColor
                    iconName: "checkmark"
                }

                Badge {
                    objectName: "task"
                    // As Installed's.
                    Layout.fillWidth: true
                    Layout.maximumWidth: implicitWidth
                    visible: !card.isSkeleton && card.isQueued
                    text: card.taskStateText()
                    textColor: Kirigami.Theme.textColor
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
