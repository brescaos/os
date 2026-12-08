// A task of the app's queue (TaskQueue), an install on the Installed page
// (InstalledPage.qml) or the one started while Zum waits to quit
// (Main.qml's finishingDialog): its package's icon, name, kind and version,
// and its progress (TaskProgress.qml), with Cancel while it waits in the
// queue (cancelRequested). Its texts come from the package: shown as plain
// text. Clicking it emits clicked(): the Installed page opens the package.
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
    required property string version
    required property string iconSource
    // What it does to its package (TaskQueue.Action): taskAction, since
    // a button's action is its own.
    required property int taskAction
    // Its zum said its first phase; else it waits.
    required property bool isRunning
    // It waits in the queue, its zum not started: Cancel shows.
    required property bool isCancellable
    // 0 to 100; -1 while it's unknown.
    required property int percent

    readonly property string kindText: SourceInfo.isTerminalTool(row.source) ? KI18n.i18nc("@info kind of package", "Terminal tool")
                                                                              : KI18n.i18nc("@info kind of package", "App")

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
                text: row.version === "" ? row.kindText
                    : KI18n.i18nc("@info %1 is the kind of package, %2 its version", "%1 · %2", row.kindText, row.version)
                textFormat: Text.PlainText
                opacity: 0.7
                elide: Text.ElideRight
            }
        }

        TaskProgress {
            objectName: "taskProgress"
            Layout.preferredWidth: Kirigami.Units.gridUnit * 10
            Layout.maximumWidth: Kirigami.Units.gridUnit * 10
            action: row.taskAction
            isRunning: row.isRunning
            isCancellable: row.isCancellable
            percent: row.percent
            onCancelRequested: row.cancelRequested()
        }
    }
}
