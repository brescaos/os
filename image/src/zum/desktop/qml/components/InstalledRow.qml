// A row of what's installed (InstalledPage.qml): the icon, the name, its kind
// and version, and Uninstall, which asks for it (uninstallRequested); while
// its uninstall is queued (isQueued), its progress (TaskProgress.qml),
// wider than Uninstall, in its place, with Cancel while it waits in the queue
// (cancelRequested). As wide as it's made, its content no wider than
// maximumContentWidth, centered (ContentPage.qml).
// Its texts come from the package: shown as plain text. Clicking it emits
// clicked(): the page opens the package. As a skeleton (isSkeleton), while
// what's installed loads, a Skeleton.qml for each of its parts, where they'd
// be, as big: the row is as tall, and it takes no clicks.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

Item {
    id: row

    required property string source
    required property string packageId
    required property string name
    required property string version
    required property string iconSource
    required property real maximumContentWidth
    // Its uninstall is waiting or running (TaskQueue).
    required property bool isQueued
    // Its uninstall runs (its zum said its first phase); else it waits.
    required property bool isTaskRunning
    // It waits in the queue, its zum not started: Cancel shows.
    required property bool isTaskCancellable
    // 0 to 100; -1 while it's unknown.
    required property int taskPercent
    property bool isSkeleton: false

    readonly property string kindText: SourceInfo.isTerminalTool(row.source) ? KI18n.i18nc("@info kind of package", "Terminal tool")
                                                                              : KI18n.i18nc("@info kind of package", "App")

    signal clicked()
    signal uninstallRequested()
    signal cancelRequested()

    implicitHeight: rowDelegate.implicitHeight

    QQC2.ItemDelegate {
        id: rowDelegate

        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, row.maximumContentWidth)
        text: row.name
        hoverEnabled: !row.isSkeleton
        down: !row.isSkeleton && rowDelegate.pressed
        onClicked: {
            if (!row.isSkeleton) {
                row.clicked();
            }
        }

        contentItem: RowLayout {
            spacing: Kirigami.Units.largeSpacing

            PackageIcon {
                Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                visible: !row.isSkeleton
                packageId: row.packageId
                name: row.name
                iconSource: row.iconSource
            }

            // As round as PackageIcon's tile.
            Skeleton {
                objectName: "iconSkeleton"
                Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                visible: row.isSkeleton
                radius: width * 0.23
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                // Empty as a skeleton, but a line tall.
                QQC2.Label {
                    Layout.fillWidth: true
                    text: row.isSkeleton ? "" : row.name
                    textFormat: Text.PlainText
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight

                    Skeleton {
                        objectName: "nameSkeleton"
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.3
                        height: parent.height * 0.7
                        visible: row.isSkeleton
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: row.isSkeleton ? ""
                        : row.version === "" ? row.kindText
                        : KI18n.i18nc("@info %1 is the kind of package, %2 its version", "%1 · %2", row.kindText, row.version)
                    textFormat: Text.PlainText
                    // Not the skeleton's: as the name's.
                    opacity: row.isSkeleton ? 1 : 0.7
                    elide: Text.ElideRight

                    Skeleton {
                        objectName: "kindSkeleton"
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width * 0.2
                        height: parent.height * 0.7
                        visible: row.isSkeleton
                    }
                }
            }

            // Its skeleton as big as it is.
            QQC2.Button {
                id: removeButton
                objectName: "remove"
                visible: !row.isSkeleton && !row.isQueued
                text: KI18n.i18nc("@action:button", "Uninstall")
                onClicked: row.uninstallRequested()
            }

            TaskProgress {
                objectName: "taskProgress"
                Layout.preferredWidth: Kirigami.Units.gridUnit * 10
                Layout.maximumWidth: Kirigami.Units.gridUnit * 10
                visible: !row.isSkeleton && row.isQueued
                action: TaskQueue.Uninstall
                isRunning: row.isTaskRunning
                isCancellable: row.isTaskCancellable
                percent: row.taskPercent
                onCancelRequested: row.cancelRequested()
            }

            Skeleton {
                objectName: "removeSkeleton"
                Layout.preferredWidth: removeButton.implicitWidth
                Layout.preferredHeight: removeButton.implicitHeight
                visible: row.isSkeleton
            }
        }
    }
}
