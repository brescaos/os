// The base of zum-desktop's pages: the view's colors, and their content no
// wider than maximumContentWidth, centered in a wider window, as the page's
// side padding. A page whose content is a list view (InstalledPage.qml) sizes
// its rows itself: ScrollablePage doesn't pad a view.
import org.kde.kirigami as Kirigami

Kirigami.ScrollablePage {
    id: page

    readonly property real maximumContentWidth: Kirigami.Units.gridUnit * 70
    readonly property real sideMargin: Math.max(Kirigami.Units.gridUnit, (page.width - page.maximumContentWidth) / 2)

    leftPadding: page.sideMargin
    rightPadding: page.sideMargin
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false
}
