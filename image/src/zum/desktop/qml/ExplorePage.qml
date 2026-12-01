// Apps and terminal tools to discover: today the featured ones of each
// source (featured.conf), Flatpak's apps, then Homebrew's tools if it's
// installed; a card opens its package's page over it, an app's (AppPage.qml)
// or a terminal tool's (ToolPage.qml). Its title comes from its entry in
// the sidebar (Main.qml).
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ki18n
import com.brescaos.zum

Kirigami.ScrollablePage {
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    // One source's featured packages: hidden where the source isn't used or
    // has none of them (Flatpak's catalog, before zum update downloads it).
    component FeaturedSection: ColumnLayout {
        id: section

        required property string title
        required property FeaturedModel packages

        Layout.fillWidth: true
        visible: section.packages.isSourceUsed && (section.packages.isLoading || section.packages.errorText !== "" || cards.count > 0)
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Heading {
            level: 2
            text: section.title
        }

        QQC2.BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            visible: section.packages.isLoading
            running: visible
        }

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: section.packages.errorText !== ""
            type: Kirigami.MessageType.Error
            text: section.packages.errorText
        }

        // As many cards in a row as fit, at least minimumCardWidth wide, the
        // rest in the rows below. Every card as wide as a column of a full
        // row, also in a row that isn't, and as tall as the tallest. A Flow,
        // not a layout: it takes the section's width, whatever its cards'.
        Flow {
            id: grid

            readonly property int minimumCardWidth: Kirigami.Units.gridUnit * 14
            readonly property int columns: Math.max(1, Math.floor((width + spacing) / (minimumCardWidth + spacing)))
            readonly property real cardWidth: (width - (columns - 1) * spacing) / columns
            readonly property real cardHeight: {
                let tallest = 0;
                for (const child of children) {
                    tallest = Math.max(tallest, child.implicitHeight);
                }
                return tallest;
            }

            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Repeater {
                id: cards
                model: section.packages
                delegate: PackageCard {
                    id: card

                    width: grid.cardWidth
                    height: grid.cardHeight
                    onClicked: Kirigami.PageStack.push(Qt.resolvedUrl(section.packages.source === "brew" ? "ToolPage.qml" : "AppPage.qml"), {
                        source: section.packages.source,
                        packageId: card.packageId,
                        name: card.name,
                        description: card.description,
                        iconSource: card.iconSource,
                    })
                }
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.gridUnit

        FeaturedSection {
            objectName: "apps"
            title: KI18n.i18nc("@title:group", "Featured")
            packages: FeaturedModel {
                source: "flatpak"
            }
        }

        FeaturedSection {
            objectName: "tools"
            title: KI18n.i18nc("@title:group", "Terminal Tools")
            packages: FeaturedModel {
                source: "brew"
            }
        }
    }
}
