// A package's actions, at the right of its name on its page (PackagePage.qml):
// once it's known whether it's installed, Install if it isn't, Uninstall if
// it is; until then, a Skeleton.qml as big as Install. No function yet.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

RowLayout {
    id: actions

    required property bool isLoading
    required property bool isInstalled

    objectName: "actions"
    spacing: Kirigami.Units.smallSpacing

    QQC2.Button {
        id: installButton
        objectName: "install"
        visible: !actions.isLoading && !actions.isInstalled
        highlighted: true
        icon.name: "download"
        text: KI18n.i18nc("@action:button", "Install")
    }

    QQC2.Button {
        objectName: "uninstall"
        visible: !actions.isLoading && actions.isInstalled
        text: KI18n.i18nc("@action:button", "Uninstall")
    }

    Skeleton {
        objectName: "actionsSkeleton"
        Layout.preferredWidth: installButton.implicitWidth
        Layout.preferredHeight: installButton.implicitHeight
        visible: actions.isLoading
    }
}
