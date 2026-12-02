// What an app may reach, as in the design ("Apps" artifact, Krita's page): a
// framed box headed Permissions. Empty for now: nothing reads them yet.
import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.ki18n

Rectangle {
    id: permissions

    readonly property color frameColor: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, Kirigami.Theme.frameContrast)

    objectName: "permissions"
    // The header inside the border: 1 pixel on every side.
    implicitHeight: header.implicitHeight + 2
    radius: Kirigami.Units.cornerRadius
    color: "transparent"
    border.color: permissions.frameColor

    Rectangle {
        id: header

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 1
        implicitHeight: title.implicitHeight + Kirigami.Units.largeSpacing * 2
        radius: permissions.radius - 1
        color: Kirigami.Theme.alternateBackgroundColor

        QQC2.Label {
            id: title
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: Kirigami.Units.largeSpacing
            text: KI18n.i18nc("@title:group", "Permissions")
            font.weight: Font.DemiBold
        }
    }
}
