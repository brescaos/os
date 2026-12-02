// A placeholder for something on its way: a shape in its place, pulsing as
// shadcn/ui's (its opacity down to half and back every 2 s); still, where
// the user turned animations off.
import QtQuick
import org.kde.kirigami as Kirigami

Rectangle {
    id: skeleton

    radius: Kirigami.Units.cornerRadius
    color: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.1)

    SequentialAnimation on opacity {
        running: skeleton.visible && Kirigami.Units.longDuration > 0
        loops: Animation.Infinite

        NumberAnimation {
            to: 0.5
            duration: 1000
            easing.type: Easing.BezierSpline
            easing.bezierCurve: [0.4, 0, 0.6, 1, 1, 1]
        }

        NumberAnimation {
            to: 1
            duration: 1000
            easing.type: Easing.BezierSpline
            easing.bezierCurve: [0.4, 0, 0.6, 1, 1, 1]
        }
    }
}
