// zum-desktop's window: the sidebar (the search field, the sections and the
// categories) and the page of the entry chosen, or the one opened from it (a
// package's), one at a time, with a back button; the page shown gives the
// window its title. An install or uninstall that fails shows why in a
// passive notification; Uninstall asks first (confirmUninstall()); closing
// or quitting while there are tasks (TaskQueue) asks first, then waits for
// the one running.
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import Qt.labs.platform as Platform
import org.kde.kirigami as Kirigami
import org.kde.ki18n

Kirigami.ApplicationWindow {
    id: root

    // The sidebar's entries: name (also the delegate's objectName), text,
    // icon and page, a file of this module.
    readonly property list<var> sections: [
        { name: "explore", text: KI18n.i18nc("@action:inmenu", "Explore"), icon: "compass", page: "pages/ExplorePage.qml" },
        { name: "installed", text: KI18n.i18nc("@action:inmenu", "Installed"), icon: "view-list-icons", page: "pages/InstalledPage.qml" },
        { name: "updates", text: KI18n.i18nc("@action:inmenu", "Updates"), icon: "download", page: "pages/UpdatesPage.qml" },
    ]
    readonly property list<var> categories: [
        { name: "development", text: KI18n.i18nc("@action:inmenu", "Development"), icon: "applications-development-symbolic", page: "pages/CategoryPage.qml" },
        { name: "graphics", text: KI18n.i18nc("@action:inmenu", "Graphics"), icon: "applications-graphics-symbolic", page: "pages/CategoryPage.qml" },
        { name: "internet", text: KI18n.i18nc("@action:inmenu", "Internet"), icon: "applications-internet-symbolic", page: "pages/CategoryPage.qml" },
        { name: "office", text: KI18n.i18nc("@action:inmenu", "Office"), icon: "applications-office-symbolic", page: "pages/CategoryPage.qml" },
        { name: "multimedia", text: KI18n.i18nc("@action:inmenu", "Multimedia"), icon: "applications-multimedia-symbolic", page: "pages/CategoryPage.qml" },
        { name: "games", text: KI18n.i18nc("@action:inmenu", "Games"), icon: "applications-games-symbolic", page: "pages/CategoryPage.qml" },
        { name: "utilities", text: KI18n.i18nc("@action:inmenu", "Utilities"), icon: "applications-utilities-symbolic", page: "pages/CategoryPage.qml" },
        { name: "terminal-tools", text: KI18n.i18nc("@action:inmenu", "Terminal Tools"), icon: "utilities-terminal-symbolic", page: "pages/CategoryPage.qml" },
    ]
    property var currentEntry: sections[0]
    // The user chose to quit once the task in progress ends (quitDialog);
    // false again if they choose not to (finishingDialog).
    property bool isQuitting: false

    // Shows the page of entry, titled as it, in place of the current one.
    function open(entry) {
        currentEntry = entry;
        pageStack.clear();
        pageStack.push(Qt.resolvedUrl(entry.page), { title: entry.text });
        if (globalDrawer.modal) {
            globalDrawer.close();
        }
    }

    // Opens package's page over the current one, an app's or a terminal
    // tool's, as its source says: package has its required properties
    // (PackagePage.qml), as a card or a list shows them.
    function openPackage(package) {
        pageStack.push(Qt.resolvedUrl(SourceInfo.isTerminalTool(package.source) ? "pages/ToolPage.qml" : "pages/AppPage.qml"), package);
    }

    // Asks whether to uninstall the package (a package's page's Uninstall,
    // and the Installed page's), and queues its uninstall (TaskQueue) if
    // the user says so: the package as its page or row shows it.
    function confirmUninstall(source, packageId, name, description, iconSource) {
        uninstallDialog.source = source;
        uninstallDialog.packageId = packageId;
        uninstallDialog.name = name;
        uninstallDialog.description = description;
        uninstallDialog.iconSource = iconSource;
        uninstallDialog.open();
    }

    // One entry of the sidebar, highlighted in the accent color while it's shown.
    component SidebarEntry: QQC2.ItemDelegate {
        required property var modelData

        Layout.fillWidth: true
        objectName: modelData.name
        text: modelData.text
        icon.name: modelData.icon
        // As System Settings' sidebar, which makes the entries as tall as its.
        icon.width: Kirigami.Units.iconSizes.smallMedium
        icon.height: Kirigami.Units.iconSizes.smallMedium
        checked: root.currentEntry.name === modelData.name
        highlighted: checked
        font.weight: checked ? Font.DemiBold : Font.Normal
        onClicked: root.open(modelData)
    }

    title: KI18n.i18nc("@title:window, %1 is the page's title", "%1 — Zum", pageStack.currentItem?.title ?? "")
    width: Kirigami.Units.gridUnit * 60
    height: Kirigami.Units.gridUnit * 40
    minimumWidth: Kirigami.Units.gridUnit * 22
    minimumHeight: Kirigami.Units.gridUnit * 20

    // A page opened from another takes its place, not a column beside it.
    pageStack.columnView.columnResizeMode: Kirigami.ColumnView.SingleColumn

    Component.onCompleted: open(currentEntry)

    // Every way to quit closes the window first (File > Quit's Qt.quit()
    // too, and the session's logout): with tasks, it asks, and waits.
    onClosing: close => {
        if (TaskQueue.count === 0) {
            return;
        }
        close.accepted = false;
        if (!root.isQuitting) {
            quitDialog.open();
        }
    }

    Connections {
        target: TaskQueue

        function onFailed(errorText: string) {
            root.showPassiveNotification(errorText, "long");
        }

        function onCountChanged() {
            if (root.isQuitting && TaskQueue.count === 0) {
                Qt.quit();
            }
        }
    }

    // Uninstall's question (confirmUninstall()), as the command line's
    // [y/N]. A Kirigami.Dialog, whose title is plain text (PromptDialog's
    // isn't): the name comes from the package's source.
    Kirigami.Dialog {
        id: uninstallDialog

        property string source
        property string packageId
        property string name
        property string description
        property string iconSource

        objectName: "uninstallDialog"
        title: KI18n.i18nc("@title:window, %1 is a package's name", "Uninstall %1?", uninstallDialog.name)
        padding: Kirigami.Units.largeSpacing
        preferredWidth: Kirigami.Units.gridUnit * 20
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                icon.name: "edit-delete"
                text: KI18n.i18nc("@action:button", "Uninstall")
                onTriggered: {
                    TaskQueue.enqueue(TaskQueue.Uninstall, uninstallDialog.source, uninstallDialog.packageId, uninstallDialog.name,
                                      uninstallDialog.description, uninstallDialog.iconSource);
                    uninstallDialog.close();
                }
            }
        ]

        ColumnLayout {
            QQC2.Label {
                Layout.fillWidth: true
                text: KI18n.i18nc("@info", "It's removed for every user of this computer. What it keeps in each user's home stays.")
                wrapMode: Text.Wrap
            }
        }
    }

    // An install or uninstall that started always ends (TaskQueue): quitting
    // removes those waiting and waits for it.
    Kirigami.PromptDialog {
        id: quitDialog

        objectName: "quitDialog"
        title: KI18n.i18nc("@title:window", "Quit Zum?")
        subtitle: KI18n.i18nc("@info", "Zum quits once it finishes what it's installing or uninstalling now. Those waiting are removed from the queue.")
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                icon.name: "application-exit"
                text: KI18n.i18nc("@action:button", "Quit When Done")
                onTriggered: {
                    TaskQueue.clearWaiting();
                    root.isQuitting = true;
                    quitDialog.close();
                    // It may have ended meanwhile.
                    if (TaskQueue.count === 0) {
                        Qt.quit();
                    } else {
                        finishingDialog.open();
                    }
                }
            }
        ]
    }

    // While quitting waits for the task in progress (TaskQueue's only row
    // then): what it does to which package, and its progress. Closing it
    // doesn't quit.
    Kirigami.Dialog {
        id: finishingDialog

        objectName: "finishingDialog"
        title: KI18n.i18nc("@title:window", "Quitting When Done")
        padding: Kirigami.Units.largeSpacing
        preferredWidth: Kirigami.Units.gridUnit * 20
        standardButtons: Kirigami.Dialog.NoButton
        customFooterActions: [
            Kirigami.Action {
                icon.name: "dialog-cancel"
                text: KI18n.i18nc("@action:button", "Don't Quit")
                onTriggered: finishingDialog.close()
            }
        ]
        onClosed: root.isQuitting = false

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            QQC2.Label {
                Layout.fillWidth: true
                text: KI18n.i18nc("@info", "Zum quits once this is done.")
                wrapMode: Text.Wrap
            }

            Repeater {
                model: TaskQueue
                delegate: ColumnLayout {
                    id: task

                    required property int action
                    required property string name
                    required property int percent

                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: task.action === TaskQueue.Install ? KI18n.i18nc("@info, %1 is a package's name", "Installing %1", task.name)
                                                                : KI18n.i18nc("@info, %1 is a package's name", "Uninstalling %1", task.name)
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                    }

                    QQC2.ProgressBar {
                        Layout.fillWidth: true
                        from: 0
                        to: 100
                        indeterminate: task.percent < 0
                        value: Math.max(0, task.percent)
                    }
                }
            }
        }
    }

    // The app's menus: in Plasma's global menu (Hexa's top bar) when there's
    // one, as Dolphin's, else in the window. Only one is loaded, so each
    // shortcut is registered once.
    Loader {
        active: Kirigami.Settings.hasPlatformMenuBar
        sourceComponent: Platform.MenuBar {
            Platform.Menu {
                title: KI18n.i18nc("@title:menu", "&File")

                Platform.MenuItem {
                    text: KI18n.i18nc("@action:inmenu", "&Quit")
                    icon.name: "application-exit"
                    shortcut: StandardKey.Quit
                    onTriggered: Qt.quit()
                }
            }

            Platform.Menu {
                title: KI18n.i18nc("@title:menu", "&Help")

                Platform.MenuItem {
                    text: KI18n.i18nc("@action:inmenu", "&About Zum")
                    icon.name: "com.brescaos.zum"
                    onTriggered: AboutDialog.open(root)
                }
            }
        }
    }

    menuBar: Loader {
        active: !Kirigami.Settings.hasPlatformMenuBar
        sourceComponent: QQC2.MenuBar {
            QQC2.Menu {
                title: KI18n.i18nc("@title:menu", "&File")

                QQC2.MenuItem {
                    objectName: "quit"
                    action: QQC2.Action {
                        text: KI18n.i18nc("@action:inmenu", "&Quit")
                        icon.name: "application-exit"
                        shortcut: StandardKey.Quit
                        onTriggered: Qt.quit()
                    }
                }
            }

            QQC2.Menu {
                title: KI18n.i18nc("@title:menu", "&Help")

                QQC2.MenuItem {
                    objectName: "about"
                    text: KI18n.i18nc("@action:inmenu", "&About Zum")
                    icon.name: "com.brescaos.zum"
                    onTriggered: AboutDialog.open(root)
                }
            }
        }
    }

    // Its entries drawn here, not as actions: Kirigami's sections give their
    // title an icon's room and their entries another indent and height.
    globalDrawer: Kirigami.GlobalDrawer {
        width: Kirigami.Units.gridUnit * 13
        // Fixed beside the pages; over them, from a handle, when the window is narrow.
        modal: !root.wideScreen
        // Gray beside the pages' white, as Kirigami draws it when it's over them.
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        Kirigami.Theme.inherit: false

        // Everything in the drawer's content, which takes the height left only
        // if something in it fills it (the spacer at the end): otherwise the
        // drawer centers it. topContent would share that height, leaving a gap.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: Kirigami.Units.smallSpacing
            spacing: 0

            // No function yet.
            Kirigami.SearchField {
                Layout.fillWidth: true
                Layout.bottomMargin: Kirigami.Units.largeSpacing
                placeholderText: KI18n.i18n("Search apps and tools…")
            }

            Repeater {
                model: root.sections
                delegate: SidebarEntry {}
            }

            QQC2.Label {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.largeSpacing * 2
                Layout.bottomMargin: Kirigami.Units.smallSpacing
                leftPadding: Kirigami.Units.largeSpacing
                text: KI18n.i18nc("@title:group", "Categories")
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                font.weight: Font.DemiBold
                opacity: 0.7
            }

            Repeater {
                model: root.categories
                delegate: SidebarEntry {}
            }

            Item {
                Layout.fillHeight: true
            }
        }
    }
}
