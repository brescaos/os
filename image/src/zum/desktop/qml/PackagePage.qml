// What every package's page shows, AppPage's and ToolPage's: its icon, name
// and description, as the card that opens it has them, then, once its
// source has said (PackageDetails), whether it's installed and the rest, a
// field each, those it doesn't say left out. Titled as the package; the
// window's back button returns to where it was opened.
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n
import com.brescaos.zum

Kirigami.ScrollablePage {
    id: page

    required property string source
    required property string packageId
    required property string name
    required property string description
    required property string iconSource
    // A badge beside the name: what kind of package it is. None if empty.
    property string kind

    readonly property PackageDetails details: PackageDetails {
        source: page.source
        packageId: page.packageId
        name: page.name
        description: page.description
    }

    // The fields with a value, in order.
    readonly property var fields: [
        { label: KI18n.i18nc("@label", "Version:"), value: page.details.version },
        { label: KI18n.i18nc("@label", "Installed:"), value: !page.details.isInstalled ? KI18n.i18nc("@info not installed", "No")
            : page.details.installedVersion === "" ? KI18n.i18nc("@info installed", "Yes")
            : KI18n.i18nc("@info installed, %1 is its version", "Yes (%1)", page.details.installedVersion) },
        { label: KI18n.i18nc("@label", "License:"), value: page.details.license },
        { label: KI18n.i18nc("@label", "Download size:"), value: page.details.downloadSize },
        { label: KI18n.i18nc("@label", "Dependencies:"), value: page.details.dependencies.join("\n") },
        { label: KI18n.i18nc("@label", "Source:"), value: page.source === "brew" ? "Homebrew" : "Flatpak" },
    ].filter(field => field.value !== "")

    title: page.name
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.gridUnit

            PackageIcon {
                Layout.preferredWidth: Kirigami.Units.iconSizes.large * 2
                Layout.preferredHeight: Kirigami.Units.iconSizes.large * 2
                Layout.alignment: Qt.AlignTop
                packageId: page.packageId
                name: page.name
                iconSource: page.iconSource
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.largeSpacing

                    // As wide as the whole name, elided only if it doesn't
                    // fit: measured apart, since an elided text's implicit
                    // width is the elided one's.
                    Kirigami.Heading {
                        id: heading
                        Layout.maximumWidth: Math.ceil(nameMetrics.advanceWidth)
                        Layout.fillWidth: true
                        level: 1
                        text: page.name
                        textFormat: Text.PlainText
                        elide: Text.ElideRight

                        TextMetrics {
                            id: nameMetrics
                            font: heading.font
                            text: heading.text
                        }
                    }

                    Badge {
                        objectName: "kind"
                        visible: page.kind !== ""
                        text: page.kind
                        textColor: Kirigami.Theme.disabledTextColor
                    }

                    Item {
                        Layout.fillWidth: true
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: page.details.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    opacity: 0.7
                }

                Badge {
                    objectName: "status"
                    Layout.topMargin: Kirigami.Units.smallSpacing
                    visible: page.details.isInstalled
                    text: page.details.isUpdateAvailable ? KI18n.i18nc("@info:status of an app", "Update available")
                                                         : KI18n.i18nc("@info:status of an app", "Installed")
                    textColor: page.details.isUpdateAvailable ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.positiveTextColor
                    iconName: page.details.isUpdateAvailable ? "download" : "checkmark"
                }
            }
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            visible: page.details.isLoading
            running: visible
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.details.errorText !== ""
            type: Kirigami.MessageType.Error
            text: page.details.errorText
        }

        // The labels in a column, their values in the next.
        GridLayout {
            objectName: "fields"
            Layout.fillWidth: true
            visible: !page.details.isLoading && page.details.errorText === ""
            flow: GridLayout.TopToBottom
            rows: Math.max(1, page.fields.length)
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.smallSpacing

            Repeater {
                model: page.fields
                delegate: QQC2.Label {
                    required property var modelData
                    Layout.alignment: Qt.AlignTop
                    text: modelData.label
                    opacity: 0.7
                }
            }

            Repeater {
                model: page.fields
                delegate: QQC2.Label {
                    required property var modelData
                    Layout.fillWidth: true
                    text: modelData.value
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                }
            }
        }

        Kirigami.UrlButton {
            objectName: "homepage"
            visible: !page.details.isLoading && page.details.homepage.toString() !== ""
            url: page.details.homepage
            text: KI18n.i18nc("@action:button", "Website")
        }
    }
}
