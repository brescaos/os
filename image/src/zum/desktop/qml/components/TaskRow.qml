// An install of the app's queue (TaskQueue) on the Installed page
// (InstalledPage.qml): its package's icon, name and kind, and its
// progress (TaskProgress.qml), with Cancel while it waits
// (cancelRequested). Its texts come from the package:
// shown as plain text. Clicking it emits clicked(): the page opens the
// package.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

QQC2.ItemDelegate {
    id: row

    required property string source
    required property string packageId
    required property string name
    required property string iconSource
    // Its zum runs; else it waits.
    required property bool isRunning
    // 0 to 100; -1 while it's unknown.
    required property int percent

    signal cancelRequested()

    text: row.name

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        PackageIcon {
            Layout.preferredWidth: Kirigami.Units.iconSizes.medium
            Layout.preferredHeight: Kirigami.Units.iconSizes.medium
            packageId: row.packageId
            name: row.name
            iconSource: row.iconSource
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            QQC2.Label {
                Layout.fillWidth: true
                text: row.name
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            QQC2.Label {
                objectName: "kind"
                Layout.fillWidth: true
                text: SourceInfo.isTerminalTool(row.source) ? KI18n.i18nc("@info kind of package", "Terminal tool")
                                                            : KI18n.i18nc("@info kind of package", "App")
                textFormat: Text.PlainText
                opacity: 0.7
                elide: Text.ElideRight
            }
        }

        TaskProgress {
            objectName: "taskProgress"
            Layout.preferredWidth: Kirigami.Units.gridUnit * 10
            Layout.maximumWidth: Kirigami.Units.gridUnit * 10
            action: TaskQueue.Install
            isRunning: row.isRunning
            percent: row.percent
            onCancelRequested: row.cancelRequested()
        }
    }
}
