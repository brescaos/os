// What's installed, apps and terminal tools in one list by name
// (InstalledModel), and above it, only while there are, the installs asked
// for (InstallTasksModel, TaskQueue's), the one started first, each a
// TaskRow.qml. Between them, the search field and the kind's list, which
// filter the list, not the installs. Each row of the list an
// InstalledRow.qml; clicking it, or an install, opens the package's page
// (Main.qml's openPackage()). Its Uninstall asks first (Main.qml's
// confirmUninstall()); while that's queued the row shows its progress, and
// Cancel takes it out of the queue while it waits, as an install's, and
// once uninstalled it leaves the list; once installed, a package shows in it
// (InstalledModel follows TaskQueue). While nothing has loaded, five
// skeleton rows below the header. Its title comes from its entry in the
// sidebar (Main.qml).
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n
import com.brescaos.zum

ContentPage {
    id: page

    ListView {
        id: list

        model: InstalledModel {
            id: installed
            taskQueue: TaskQueue
        }

        // The installs asked for, the search field and the kind's list, the
        // errors of the sources that failed, then how many show.
        header: ColumnLayout {
            x: (list.width - width) / 2
            width: Math.min(list.width, page.maximumContentWidth)
            spacing: 0

            Kirigami.ListSectionHeader {
                objectName: "installTasksHeader"
                Layout.fillWidth: true
                visible: installTasks.count > 0
                text: KI18n.i18nc("@title:group, %1 is how many", "Installing · %1", installTasks.count)
            }

            Repeater {
                id: installTasks

                model: InstallTasksModel {
                    sourceModel: TaskQueue
                }
                delegate: TaskRow {
                    id: task

                    required property string description

                    Layout.fillWidth: true
                    onClicked: applicationWindow().openPackage({
                        source: task.source,
                        packageId: task.packageId,
                        name: task.name,
                        description: task.description,
                        iconSource: task.iconSource,
                    })
                    onCancelRequested: TaskQueue.cancel(task.source, task.packageId)
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.margins: Kirigami.Units.largeSpacing
                spacing: Kirigami.Units.largeSpacing

                Kirigami.SearchField {
                    objectName: "filter"
                    Layout.fillWidth: true
                    placeholderText: KI18n.i18nc("@info:placeholder", "Filter…")
                    onAccepted: installed.filterText = text
                }

                QQC2.ComboBox {
                    objectName: "kind"
                    textRole: "text"
                    valueRole: "kind"
                    model: [
                        { kind: InstalledModel.AllKinds, text: KI18n.i18nc("@item:inlistbox which packages show", "All") },
                        { kind: InstalledModel.Apps, text: KI18n.i18nc("@item:inlistbox which packages show", "Apps") },
                        { kind: InstalledModel.Tools, text: KI18n.i18nc("@item:inlistbox which packages show", "Terminal Tools") },
                    ]
                    Component.onCompleted: currentIndex = indexOfValue(installed.kind)
                    onActivated: installed.kind = currentValue
                }
            }

            Repeater {
                model: installed.errorTexts
                delegate: Kirigami.InlineMessage {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.margins: Kirigami.Units.largeSpacing
                    visible: true
                    type: Kirigami.MessageType.Error
                    text: modelData
                }
            }

            Kirigami.ListSectionHeader {
                Layout.fillWidth: true
                visible: list.count > 0
                text: {
                    switch (installed.kind) {
                    case InstalledModel.Apps:
                        return KI18n.i18nc("@title:group, %1 is how many", "Apps · %1", list.count);
                    case InstalledModel.Tools:
                        return KI18n.i18nc("@title:group, %1 is how many", "Terminal Tools · %1", list.count);
                    default:
                        return KI18n.i18nc("@title:group, %1 is how many", "Apps and Terminal Tools · %1", list.count);
                    }
                }
            }
        }

        // As wide as the list, which places it at its left edge.
        delegate: InstalledRow {
            id: row

            required property string description

            width: ListView.view.width
            maximumContentWidth: page.maximumContentWidth
            onClicked: applicationWindow().openPackage({
                source: row.source,
                packageId: row.packageId,
                name: row.name,
                description: row.description,
                iconSource: row.iconSource,
            })
            onUninstallRequested: applicationWindow().confirmUninstall({
                source: row.source,
                packageId: row.packageId,
                name: row.name,
                version: row.version,
                description: row.description,
                iconSource: row.iconSource,
            })
            onCancelRequested: TaskQueue.cancel(row.source, row.packageId)
        }

        footer: Column {
            width: list.width

            Repeater {
                model: installed.isLoading && list.count === 0 ? 5 : 0
                delegate: InstalledRow {
                    width: parent.width
                    maximumContentWidth: page.maximumContentWidth
                    isSkeleton: true
                    source: ""
                    packageId: ""
                    name: ""
                    version: ""
                    iconSource: ""
                    isQueued: false
                    isTaskRunning: false
                    isTaskCancellable: false
                    taskPercent: -1
                }
            }
        }

        // In the space below the header, which the installs can make tall.
        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: list.headerItem ? list.headerItem.height / 2 : 0
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: !installed.isLoading && list.count === 0 && installed.errorTexts.length === 0
            text: installed.filterText === "" && installed.kind === InstalledModel.AllKinds
                ? KI18n.i18nc("@info:placeholder", "Nothing installed yet")
                : KI18n.i18nc("@info:placeholder", "Nothing installed matches")
        }
    }
}
