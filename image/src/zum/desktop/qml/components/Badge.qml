// A soft badge beside a line of text, and shorter than it: the background
// tinted with textColor, its icon (if any) and its text in textColor. Narrower
// than its text (a layout's), the text elides.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Rectangle {
    id: badge

    required property string text
    required property color textColor
    property string iconName

    implicitWidth: row.implicitWidth + Kirigami.Units.largeSpacing * 2
    implicitHeight: row.implicitHeight + Kirigami.Units.smallSpacing / 2
    radius: height / 2
    color: Kirigami.ColorUtils.tintWithAlpha(Kirigami.Theme.backgroundColor, badge.textColor, 0.15)

    RowLayout {
        id: row
        anchors.centerIn: parent
        width: Math.min(row.implicitWidth, badge.width - Kirigami.Units.largeSpacing * 2)
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Icon {
            Layout.preferredWidth: Kirigami.Units.iconSizes.sizeForLabels
            Layout.preferredHeight: Kirigami.Units.iconSizes.sizeForLabels
            visible: badge.iconName !== ""
            source: badge.iconName
            color: badge.textColor
            isMask: true
        }

        QQC2.Label {
            objectName: "badgeText"
            Layout.fillWidth: true
            text: badge.text
            color: badge.textColor
            font.pointSize: Kirigami.Theme.smallFont.pointSize
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
    }
}
