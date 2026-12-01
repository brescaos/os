/*
    SPDX-FileCopyrightText: 2017 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2017 The Qt Company Ltd.
    SPDX-FileCopyrightText: 2023 ivan tkachenko <me@ratijas.tk>

    SPDX-License-Identifier: LGPL-3.0-only OR GPL-2.0-or-later
*/

// KDE's desktop style's Button (kf6-qqc2-desktop-style), but a highlighted
// one, an app's main action, filled with the accent color, its border a
// little darker, its icon and text in the selection's text color. KDE's
// style draws a button whole, its icon and text too, and only rings a
// highlighted one as if it had the focus; so here a highlighted one is
// drawn whole in QML over KDE's, left transparent, which still gives the
// button its size, the same as any other's.

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.qqc2desktopstyle.private as StylePrivate

T.Button {
    id: controlRoot

    Kirigami.Theme.colorSet: Kirigami.Theme.Button
    Kirigami.Theme.inherit: false

    implicitWidth: Math.max((text && display !== T.AbstractButton.IconOnly ?
        implicitBackgroundWidth : implicitHeight) + leftInset + rightInset,
        implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    baselineOffset: background ? background.y + background.baselineOffset : 0

    hoverEnabled: Qt.styleHints.useHoverEffects

    Kirigami.MnemonicData.enabled: enabled && visible
    Kirigami.MnemonicData.controlType: Kirigami.MnemonicData.ActionElement
    Kirigami.MnemonicData.label: display !== T.AbstractButton.IconOnly ? text : ""
    Kirigami.MnemonicData.onActiveChanged: styleItem.updateItem()
    Shortcut {
        //in case of explicit & the button manages it by itself
        enabled: !(RegExp(/\&[^\&]/).test(controlRoot.text))
        sequence: controlRoot.Kirigami.MnemonicData.sequence
        onActivated: controlRoot.animateClick()
    }
    background: Item {
        implicitWidth: styleItem.implicitWidth
        implicitHeight: styleItem.implicitHeight
        baselineOffset: styleItem.baselineOffset

        StylePrivate.StyleItem {
            id: styleItem

            anchors.fill: parent
            // Transparent, not hidden, under a highlighted button: it still
            // gives the button its size.
            opacity: controlRoot.highlighted ? 0 : 1
            control: controlRoot
            elementType: "button"
            sunken: controlRoot.down
            on: controlRoot.checkable && controlRoot.checked
            flat: controlRoot.flat
            hover: controlRoot.hovered
            text: controlRoot.Kirigami.MnemonicData.mnemonicLabel
            hasFocus: controlRoot.activeFocus
            activeControl: controlRoot.Accessible.defaultButton ? "default" : ""
            properties: {
                "icon": controlRoot.display !== T.AbstractButton.TextOnly
                    ? (controlRoot.icon.name !== "" ? controlRoot.icon.name : controlRoot.icon.source) : null,
                "iconColor": Qt.colorEqual(controlRoot.icon.color, "transparent") ? Kirigami.Theme.textColor : controlRoot.icon.color,
                "iconWidth": controlRoot.icon.width,
                "iconHeight": controlRoot.icon.height,

                "menu": controlRoot.Accessible.role === Accessible.ButtonMenu
            }
        }

        // A highlighted button: darker while pressed, lighter under the
        // pointer, its border thicker with the keyboard's focus.
        Rectangle {
            anchors.fill: parent
            visible: controlRoot.highlighted
            radius: Kirigami.Units.cornerRadius
            color: controlRoot.down ? Qt.darker(Kirigami.Theme.highlightColor, 1.1)
                : controlRoot.hovered ? Qt.lighter(Kirigami.Theme.highlightColor, 1.06)
                : Kirigami.Theme.highlightColor
            border.color: Qt.darker(Kirigami.Theme.highlightColor, 1.12)
            border.width: controlRoot.visualFocus ? 2 : 1
            opacity: controlRoot.enabled ? 1 : 0.5

            // Centered on whole pixels, as the text around it.
            RowLayout {
                x: Math.round((parent.width - width) / 2)
                y: Math.round((parent.height - height) / 2)
                spacing: Kirigami.Units.smallSpacing

                // As big as KDE's style draws it: small, unless the button
                // says.
                Kirigami.Icon {
                    Layout.preferredWidth: controlRoot.icon.width > 0 ? controlRoot.icon.width : Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: controlRoot.icon.height > 0 ? controlRoot.icon.height : Kirigami.Units.iconSizes.small
                    visible: controlRoot.display !== T.AbstractButton.TextOnly && source !== ""
                    source: controlRoot.icon.name !== "" ? controlRoot.icon.name : controlRoot.icon.source
                    // A mask, so it's in the selection's text color, as the
                    // text, whatever colors the icon has: a theme's icon
                    // kept the text color (white on Hexa Dark).
                    isMask: true
                    color: Kirigami.Theme.highlightedTextColor
                }

                Text {
                    visible: controlRoot.display !== T.AbstractButton.IconOnly
                    text: controlRoot.Kirigami.MnemonicData.richTextLabel
                    textFormat: Text.StyledText
                    font: controlRoot.font
                    color: Kirigami.Theme.highlightedTextColor
                }
            }
        }
    }
}
