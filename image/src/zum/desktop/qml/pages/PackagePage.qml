// What every package's page shows, AppPage's and ToolPage's: its icon, name
// and description, as the card that opens it has them, its actions at the
// right of the name (PackageActions.qml: Install queues its install
// (TaskQueue), Uninstall asks first (Main.qml's confirmUninstall()), Cancel
// takes a waiting one out of the queue), then,
// once its source has said (PackageDetails), whether it's installed, About (its full
// description, else its one-line one) and the rest, a field each, those it
// doesn't say left out, the website last, a link; until it has, a
// Skeleton.qml for each of those: the badge, About's heading and lines and
// the fields' labels and values, where they'll be. Titled as the package;
// the window's back button returns to where it was opened.
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n
import com.brescaos.zum

ContentPage {
    id: page

    required property string source
    required property string packageId
    required property string name
    required property string description
    required property string iconSource
    // A badge beside the name: what kind of package it is. None if empty.
    property string kind
    // What a page shows under the header (AppPage's screenshots), and in the
    // right column, above the fields (AppPage's permissions).
    property alias sections: sectionsLayout.data
    property alias asideSections: asideSectionsLayout.data

    readonly property PackageDetails details: PackageDetails {
        source: page.source
        packageId: page.packageId
        name: page.name
        description: page.description
        taskQueue: TaskQueue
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
        { label: KI18n.i18nc("@label", "Source:"), value: SourceInfo.name(page.source) },
    ].filter(field => field.value !== "")

    // A line of text on its way: empty, but a line tall, a Skeleton.qml
    // filling widthFraction of it.
    component LineSkeleton: QQC2.Label {
        id: line

        property real widthFraction: 1

        Skeleton {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width * line.widthFraction
            height: parent.height * 0.7
        }
    }

    title: page.name

    ColumnLayout {
        id: content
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

                    // Centered on the name. None if what it is can't be
                    // known.
                    PackageActions {
                        Layout.alignment: Qt.AlignVCenter
                        visible: page.details.errorText === ""
                        isLoading: page.details.isLoading
                        isInstalled: page.details.isInstalled
                        isQueued: page.details.isQueued
                        taskAction: page.details.taskAction
                        isTaskRunning: page.details.isTaskRunning
                        isTaskCancellable: page.details.isTaskCancellable
                        taskPercent: page.details.taskPercent
                        // Half the page's content, at most (the owner).
                        progressWidth: content.width / 2
                        onInstallRequested: TaskQueue.enqueue(TaskQueue.Install, {
                            source: page.source,
                            packageId: page.packageId,
                            name: page.name,
                            version: page.details.version,
                            description: page.description,
                            iconSource: page.iconSource,
                        })
                        onUninstallRequested: applicationWindow().confirmUninstall({
                            source: page.source,
                            packageId: page.packageId,
                            name: page.name,
                            version: page.details.installedVersion,
                            description: page.description,
                            iconSource: page.iconSource,
                        })
                        onCancelRequested: TaskQueue.cancel(page.source, page.packageId)
                    }
                }

                QQC2.Label {
                    Layout.fillWidth: true
                    text: page.details.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    opacity: 0.7
                }

                // The badge, and its skeleton over it while that's unknown.
                Item {
                    Layout.topMargin: Kirigami.Units.smallSpacing
                    implicitWidth: status.implicitWidth
                    implicitHeight: status.implicitHeight

                    Badge {
                        id: status
                        objectName: "status"
                        anchors.fill: parent
                        // Transparent, not hidden, when it isn't installed or
                        // while that's unknown: its room stays, so the name and
                        // description don't move when it shows.
                        opacity: page.details.isInstalled ? 1 : 0
                        text: page.details.isUpdateAvailable ? KI18n.i18nc("@info:status of an app", "Update available")
                                                             : KI18n.i18nc("@info:status of an app", "Installed")
                        textColor: page.details.isUpdateAvailable ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.positiveTextColor
                        iconName: page.details.isUpdateAvailable ? "download" : "checkmark"
                    }

                    Skeleton {
                        objectName: "statusSkeleton"
                        anchors.fill: parent
                        visible: page.details.isLoading
                        radius: height / 2
                    }
                }
            }

        }

        ColumnLayout {
            id: sectionsLayout
            Layout.fillWidth: true
            spacing: Kirigami.Units.gridUnit
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: page.details.errorText !== ""
            type: Kirigami.MessageType.Error
            text: page.details.errorText
        }

        // As in the design ("Apps" artifact, Krita's page): About on the
        // left; on the right, what a page puts there (AppPage's
        // permissions) and the fields. One under the other where it's
        // narrow, or without About. Placed by hand, in the design's 1.6 to 1,
        // from the page's width only: a layout would size the columns by
        // their content too, which a long field (Homebrew's licenses) makes
        // take most of it.
        Item {
            id: columns

            readonly property bool isWide: page.width > Kirigami.Units.gridUnit * 40 && about.visible
            readonly property real spacing: Kirigami.Units.gridUnit * 2
            readonly property real aboutWidth: columns.isWide ? (columns.width - columns.spacing) * 16 / 26 : columns.width

            Layout.fillWidth: true
            implicitHeight: columns.isWide ? Math.max(about.implicitHeight, aside.implicitHeight)
                : (about.visible ? about.implicitHeight + Kirigami.Units.gridUnit : 0) + aside.implicitHeight
            visible: !page.details.isLoading && page.details.errorText === ""

            ColumnLayout {
                id: about
                objectName: "about"
                width: columns.aboutWidth
                visible: aboutText.text !== ""
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Heading {
                    level: 2
                    text: KI18n.i18nc("@title:group", "About")
                }

                // Its full description, or, where its source has none
                // (Homebrew), its one-line one again.
                QQC2.Label {
                    id: aboutText
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: page.details.fullDescription !== "" ? page.details.fullDescription : page.details.description
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    lineHeight: 1.2
                }
            }

            ColumnLayout {
                id: aside
                x: columns.isWide ? columns.aboutWidth + columns.spacing : 0
                y: columns.isWide || !about.visible ? 0 : about.implicitHeight + Kirigami.Units.gridUnit
                width: columns.isWide ? columns.width - columns.aboutWidth - columns.spacing : columns.width
                spacing: Kirigami.Units.gridUnit

                ColumnLayout {
                    id: asideSectionsLayout
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.gridUnit
                }

                // The labels in a column, their values in the next; the
                // website last, a link. Hidden items take no row.
                GridLayout {
                    id: fields

                    readonly property bool hasHomepage: page.details.homepage.toString() !== ""

                    objectName: "fields"
                    Layout.fillWidth: true
                    flow: GridLayout.TopToBottom
                    rows: Math.max(1, page.fields.length + (fields.hasHomepage ? 1 : 0))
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

                    QQC2.Label {
                        Layout.alignment: Qt.AlignTop
                        visible: fields.hasHomepage
                        text: KI18n.i18nc("@label", "Website:")
                        opacity: 0.7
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

                    Kirigami.UrlButton {
                        objectName: "homepage"
                        Layout.fillWidth: true
                        visible: fields.hasHomepage
                        url: page.details.homepage
                        text: page.details.homepage.toString()
                        // Kirigami centers a link in its width; the values are left.
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                    }
                }
            }
        }

        // The columns' skeleton while its source hasn't said: About's
        // heading and lines, and the fields' labels and values, placed as
        // the columns place them where About has a text.
        Item {
            id: columnsSkeleton

            readonly property bool isWide: page.width > Kirigami.Units.gridUnit * 40

            objectName: "columnsSkeleton"
            Layout.fillWidth: true
            implicitHeight: columnsSkeleton.isWide ? Math.max(aboutSkeleton.implicitHeight, fieldsSkeleton.implicitHeight)
                : aboutSkeleton.implicitHeight + Kirigami.Units.gridUnit + fieldsSkeleton.implicitHeight
            visible: page.details.isLoading

            ColumnLayout {
                id: aboutSkeleton
                width: columnsSkeleton.isWide ? (columnsSkeleton.width - columns.spacing) * 16 / 26 : columnsSkeleton.width
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Heading {
                    level: 2

                    Skeleton {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Kirigami.Units.gridUnit * 5
                        height: parent.height * 0.7
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0

                    Repeater {
                        model: [1, 1, 1, 0.9, 0.6]
                        delegate: LineSkeleton {
                            required property real modelData
                            Layout.fillWidth: true
                            lineHeight: 1.2
                            widthFraction: modelData
                        }
                    }
                }
            }

            ColumnLayout {
                id: fieldsSkeleton
                x: columnsSkeleton.isWide ? aboutSkeleton.width + columns.spacing : 0
                y: columnsSkeleton.isWide ? 0 : aboutSkeleton.implicitHeight + Kirigami.Units.gridUnit
                width: columnsSkeleton.isWide ? columnsSkeleton.width - aboutSkeleton.width - columns.spacing : columnsSkeleton.width
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: 4
                    delegate: RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.gridUnit

                        LineSkeleton {
                            Layout.preferredWidth: Kirigami.Units.gridUnit * 5
                            widthFraction: 0.8
                        }

                        LineSkeleton {
                            Layout.fillWidth: true
                            widthFraction: 0.6
                        }
                    }
                }
            }
        }
    }
}
