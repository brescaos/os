// zum-desktop's window: it opens on Explore, every entry of the sidebar
// shows its page, titled as the entry, and titles the window, and without a
// global menu (offscreen) the window has its own, with File > Quit and
// Help > About Zum.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    name: "Main"
    when: windowShown

    Component {
        id: mainComponent
        Main {}
    }

    function createWindow() {
        const window = createTemporaryObject(mainComponent, null);
        verify(window, "Main.qml didn't load");
        return window;
    }

    function test_opensOnExplore() {
        const window = createWindow();
        compare(window.pageStack.depth, 1);
        compare(window.pageStack.currentItem.title, "Explore");
        compare(window.title, "Explore — Zum");
        verify(findChild(window.globalDrawer.contentItem, "explore").checked);
    }

    function test_entryShowsItsPage_data() {
        return [
            { tag: "installed", title: "Installed" },
            { tag: "updates", title: "Updates" },
            { tag: "development", title: "Development" },
            { tag: "terminal-tools", title: "Terminal Tools" },
        ];
    }

    function test_entryShowsItsPage(data) {
        const window = createWindow();
        const entry = findChild(window.globalDrawer.contentItem, data.tag);
        mouseClick(entry);
        compare(window.pageStack.depth, 1);
        compare(window.pageStack.currentItem.title, data.title);
        compare(window.title, data.title + " — Zum");
        verify(entry.checked);
        verify(!findChild(window.globalDrawer.contentItem, "explore").checked);
    }

    function test_windowMenus() {
        const window = createWindow();
        const quit = findChild(window.menuBar, "quit");
        verify(quit, "File > Quit is missing from the window's menu bar");
        compare(quit.text, "&Quit");
        compare(quit.action.shortcut, StandardKey.Quit);
        const about = findChild(window.menuBar, "about");
        verify(about, "Help > About Zum is missing from the window's menu bar");
        compare(about.text, "&About Zum");
    }
}
