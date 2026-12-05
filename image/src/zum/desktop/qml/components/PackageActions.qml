// A package's actions, at the right of its name on its page (PackagePage.qml):
// once it's known whether it's installed, Install if it isn't, Uninstall if
// it is; until then, a Skeleton.qml as big as Install. Each asks for its
// task (installRequested, uninstallRequested); while the task is queued,
// waiting or running, a progress bar as wide as the button it replaces
// takes its place, indeterminate until the task says its percent.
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
    // 0 to 100; -1 while it's unknown.
    required property int taskPercent

    signal installRequested()
    signal uninstallRequested()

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
        id: uninstallButton
        objectName: "uninstall"
        visible: !actions.isLoading && actions.isInstalled && !actions.isQueued
        text: KI18n.i18nc("@action:button", "Uninstall")
        onClicked: actions.uninstallRequested()
    }

    // Installed, its task is an uninstall: Uninstall's place.
    QQC2.ProgressBar {
        objectName: "taskProgress"
        Layout.preferredWidth: actions.isInstalled ? uninstallButton.implicitWidth : installButton.implicitWidth
        visible: actions.isQueued
        from: 0
        to: 100
        indeterminate: actions.taskPercent < 0
        value: Math.max(0, actions.taskPercent)
    }

    Skeleton {
        objectName: "actionsSkeleton"
        Layout.preferredWidth: installButton.implicitWidth
        Layout.preferredHeight: installButton.implicitHeight
        visible: actions.isLoading && !actions.isQueued
    }
}
