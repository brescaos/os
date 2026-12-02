// A package's icon: its source's where it has one and it's found, else a
// tile made from its id, the same color for the same id.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    // An image the module has.
    readonly property string iconFile: "qrc:/qt/qml/com/brescaos/zum/desktop/qml/images/tool-mark.svg"

    name: "PackageIcon"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 100
    height: 100

    Component {
        id: iconComponent
        PackageIcon {
            width: 48
            height: 48
        }
    }

    function createIcon(properties) {
        const icon = createTemporaryObject(iconComponent, testCase, Object.assign({
            packageId: "git",
            name: "git",
            iconSource: "",
        }, properties));
        verify(icon, "PackageIcon.qml didn't load");
        return icon;
    }

    function test_withoutAnIconShowsATile() {
        const icon = createIcon({});
        const tile = findChild(icon, "tile");
        verify(tile.visible);
        compare(tile.color, icon.tileColor("git"));
    }

    function test_withAnIconShowsNoTile() {
        const icon = createIcon({ iconSource: testCase.iconFile });
        tryVerify(() => !findChild(icon, "tile").visible);
    }

    function test_withAnIconTheThemeDoesntHaveShowsATile() {
        const icon = createIcon({ iconSource: "org.example.NotInAnyTheme" });
        tryVerify(() => findChild(icon, "tile").visible);
    }

    function test_tileColorDependsOnlyOnTheId() {
        const icon = createIcon({});
        compare(icon.tileColor("git"), icon.tileColor("git"));
        verify(icon.tileColor("git") !== icon.tileColor("htop"));
    }
}
