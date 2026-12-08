// A queued task's progress (TaskQueue), where its package shows: its state,
// Waiting until it runs (in the queue, or its zum waiting for polkit's
// password or for another zum), then Installing or Uninstalling, and at its
// right its percent once zum says one, above a bar, empty while it waits and
// indeterminate while it runs without a percent; at the bar's right,
// centered on it, Cancel, an icon, which asks to take the task out of the
// queue (cancelRequested), only while it can be (isCancellable): once its
// zum starts, as root, the app can't stop it, and Cancel hides, its room
// kept, so the bar doesn't move.
// At most as wide as it's made (Layout.maximumWidth), narrower where there's
// no room.
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n

ColumnLayout {
    id: progress

    // TaskQueue.Install or TaskQueue.Uninstall.
    required property int action
    // Its zum said its first phase; else it waits.
    required property bool isRunning
    // It waits in the queue, its zum not started: Cancel shows.
    required property bool isCancellable
    // 0 to 100; -1 while it's unknown.
    required property int percent

    signal cancelRequested()

    spacing: 0

    // Its percent ends where the bar does.
    RowLayout {
        Layout.fillWidth: true
        Layout.rightMargin: cancelArea.Layout.preferredWidth + barRow.spacing
        spacing: Kirigami.Units.smallSpacing

        QQC2.Label {
            objectName: "state"
            Layout.fillWidth: true
            text: !progress.isRunning ? KI18n.i18nc("@info a queued task's state", "Waiting")
                : progress.action === TaskQueue.Install ? KI18n.i18nc("@info a queued task's state", "Installing")
                : KI18n.i18nc("@info a queued task's state", "Uninstalling")
            font: Kirigami.Theme.smallFont
            opacity: 0.7
            elide: Text.ElideRight
        }

        QQC2.Label {
            objectName: "percent"
            visible: progress.isRunning && progress.percent >= 0
            text: KI18n.i18nc("@info a task's percent, %1 is from 0 to 100", "%1%", progress.percent)
            font: Kirigami.Theme.smallFont
            opacity: 0.7
        }
    }

    // As tall as Cancel: both centered on the same line.
    RowLayout {
        id: barRow

        Layout.fillWidth: true
        spacing: Kirigami.Units.smallSpacing

        QQC2.ProgressBar {
            objectName: "bar"
            Layout.fillWidth: true
            from: 0
            to: 100
            indeterminate: progress.isRunning && progress.percent < 0
            value: Math.max(0, progress.percent)
        }

        // Cancel's room, kept while it's hidden. Compact, its size set
        // here (a style's background can't make it bigger), so the
        // progress is hardly taller than the button it replaces.
        Item {
            id: cancelArea

            Layout.preferredWidth: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing
            Layout.preferredHeight: Kirigami.Units.iconSizes.small + Kirigami.Units.smallSpacing

            QQC2.ToolButton {
                objectName: "cancel"
                anchors.fill: parent
                padding: 0
                visible: progress.isCancellable
                icon.name: "dialog-cancel"
                icon.width: Kirigami.Units.iconSizes.small
                icon.height: Kirigami.Units.iconSizes.small
                text: KI18n.i18nc("@action:button take a waiting task out of the queue", "Cancel")
                display: QQC2.AbstractButton.IconOnly
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                onClicked: progress.cancelRequested()
            }
        }
    }
}
