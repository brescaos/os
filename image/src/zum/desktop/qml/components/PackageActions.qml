// A package's actions, at the right of its name on its page (PackagePage.qml):
// once it's known whether it's installed, Install if it isn't, Uninstall if
// it is (no function yet); until then, a Skeleton.qml as big as Install.
// Install asks for it (installRequested); while it's queued, waiting or
// installing, a progress bar as wide as Install takes its place,
// indeterminate until the install says its percent.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

RowLayout {
    id: actions

    required property bool isLoading
    required property bool isInstalled
    // Waiting to be installed, or installing (InstallQueue).
    required property bool isQueued
    // 0 to 100; -1 while it's unknown.
    required property int installPercent

    signal installRequested()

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
    }

    QQC2.ProgressBar {
        objectName: "installProgress"
        Layout.preferredWidth: installButton.implicitWidth
        visible: actions.isQueued
        from: 0
        to: 100
        indeterminate: actions.installPercent < 0
        value: Math.max(0, actions.installPercent)
    }

    Skeleton {
        objectName: "actionsSkeleton"
        Layout.preferredWidth: installButton.implicitWidth
        Layout.preferredHeight: installButton.implicitHeight
        visible: actions.isLoading && !actions.isQueued
    }
}
