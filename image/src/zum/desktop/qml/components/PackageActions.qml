// A package's actions, at the right of its name on its page (PackagePage.qml):
// once it's known whether it's installed, Install if it isn't, Uninstall if
// it is; until then, a Skeleton.qml as big as Install. Each asks for its
// task (installRequested, uninstallRequested); while the task is queued,
// waiting or running, its progress (TaskProgress.qml), at most
// progressWidth wide, takes its place, with Cancel while it waits
// in the queue (cancelRequested).
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

RowLayout {
    id: actions

    required property bool isLoading
    required property bool isInstalled
    // Its install or uninstall is waiting or running (TaskQueue).
    required property bool isQueued
    // Its task's TaskQueue.Action, whether it runs (its zum said its first
    // phase) and whether it waits in the queue (Cancel); while it's queued.
    required property int taskAction
    required property bool isTaskRunning
    required property bool isTaskCancellable
    // 0 to 100; -1 while it's unknown.
    required property int taskPercent
    // Its progress's width while its task is queued, at most:
    // narrower where there's no room.
    required property real progressWidth

    signal installRequested()
    signal uninstallRequested()
    signal cancelRequested()

    objectName: "actions"
    spacing: Kirigami.Units.smallSpacing

    QQC2.Button {
        id: installButton
        objectName: "install"
        visible: !actions.isLoading && !actions.isInstalled && !actions.isQueued
        highlighted: true
        icon.name: "download"
        text: KI18n.i18nc("@action:button", "Install")
        onClicked: actions.installRequested()
    }

    QQC2.Button {
        objectName: "uninstall"
        visible: !actions.isLoading && actions.isInstalled && !actions.isQueued
        text: KI18n.i18nc("@action:button", "Uninstall")
        onClicked: actions.uninstallRequested()
    }

    TaskProgress {
        objectName: "taskProgress"
        Layout.preferredWidth: actions.progressWidth
        Layout.maximumWidth: actions.progressWidth
        visible: actions.isQueued
        action: actions.taskAction
        isRunning: actions.isTaskRunning
        isCancellable: actions.isTaskCancellable
        percent: actions.taskPercent
        onCancelRequested: actions.cancelRequested()
    }

    Skeleton {
        objectName: "actionsSkeleton"
        Layout.preferredWidth: installButton.implicitWidth
        Layout.preferredHeight: installButton.implicitHeight
        visible: actions.isLoading && !actions.isQueued
    }
}
