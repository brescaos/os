// What's installed, apps and terminal tools in one list by name
// (InstalledModel), filtered by what's typed in the search field and by the
// kind chosen in the list beside it, both at the top of the list. Each row:
// the icon, the name, its kind and version, and Uninstall (no function yet);
// clicking it opens the package's page (Main.qml's openPackage()). The rows
// no wider than the page's content (ContentPage.qml). Its title comes from
// its entry in the sidebar (Main.qml).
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
        }

        // The search field and the kind's list, the errors of the sources that
        // failed, then how many show.
        header: ColumnLayout {
            x: (list.width - width) / 2
            width: Math.min(list.width, page.maximumContentWidth)
            spacing: 0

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

        delegate: Item {
            id: row

            required property string source
            required property string packageId
            required property string name
            required property string version
            required property string description
            required property string iconSource

            readonly property string kindText: row.source === "brew" ? KI18n.i18nc("@info kind of package", "Terminal tool")
                                                                    : KI18n.i18nc("@info kind of package", "App")

            // As wide as the list, which places it at its left edge; the row
            // in it no wider than the page's content, centered
            // (ContentPage.qml).
            width: ListView.view.width
            implicitHeight: rowDelegate.implicitHeight

            QQC2.ItemDelegate {
                id: rowDelegate

                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width, page.maximumContentWidth)
                text: row.name
                onClicked: applicationWindow().openPackage({
                    source: row.source,
                    packageId: row.packageId,
                    name: row.name,
                    description: row.description,
                    iconSource: row.iconSource,
                })

                contentItem: RowLayout {
                    spacing: Kirigami.Units.largeSpacing

                    PackageIcon {
                        Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                        packageId: row.packageId
                        name: row.name
                        iconSource: row.iconSource
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.name
                            textFormat: Text.PlainText
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.version === "" ? row.kindText
                                : KI18n.i18nc("@info %1 is the kind of package, %2 its version", "%1 · %2", row.kindText, row.version)
                            textFormat: Text.PlainText
                            opacity: 0.7
                            elide: Text.ElideRight
                        }
                    }

                    // No function yet.
                    QQC2.Button {
                        objectName: "remove"
                        text: KI18n.i18nc("@action:button", "Uninstall")
                    }
                }
            }
        }

        QQC2.BusyIndicator {
            anchors.centerIn: parent
            visible: installed.isLoading && list.count === 0
            running: visible
        }

        Kirigami.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 4
            visible: !installed.isLoading && list.count === 0 && installed.errorTexts.length === 0
            text: installed.filterText === "" && installed.kind === InstalledModel.AllKinds
                ? KI18n.i18nc("@info:placeholder", "Nothing installed yet")
                : KI18n.i18nc("@info:placeholder", "Nothing installed matches")
        }
    }
}
