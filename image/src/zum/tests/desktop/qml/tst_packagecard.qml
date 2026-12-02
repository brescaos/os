// A package's card: its icon, or a tile where its source has none, whether
// it's installed, a click that says so, and its skeleton.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    // An image the module has.
    readonly property string iconFile: "qrc:/qt/qml/com/brescaos/zum/desktop/qml/images/tool-mark.svg"

    name: "PackageCard"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 400
    height: 200

    Component {
        id: cardComponent
        PackageCard {}
    }

    SignalSpy {
        id: clickedSpy
        signalName: "clicked"
    }

    function createCard(properties) {
        const card = createTemporaryObject(cardComponent, testCase, Object.assign({
            packageId: "git",
            name: "git",
            description: "Distributed revision control system",
            iconSource: "",
            isInstalled: false,
        }, properties));
        verify(card, "PackageCard.qml didn't load");
        return card;
    }

    function test_withoutAnIconShowsATile() {
        const card = createCard({});
        verify(findChild(card, "tile").visible);
        verify(!findChild(card, "installed").visible);
    }

    function test_withAnIconShowsNoTile() {
        const card = createCard({ iconSource: testCase.iconFile, isInstalled: true });
        tryVerify(() => !findChild(card, "tile").visible);
        verify(findChild(card, "installed").visible);
    }

    function test_skeletonShowsAShapeForEachPart() {
        const card = createCard({ isSkeleton: true });
        verify(findChild(card, "iconSkeleton").visible);
        verify(findChild(card, "nameSkeleton").visible);
        verify(findChild(card, "descriptionSkeleton").visible);
        verify(!findChild(card, "tile").visible);
        verify(!findChild(card, "installed").visible);
    }

    function test_cardShowsNoSkeleton() {
        const card = createCard({});
        verify(!findChild(card, "iconSkeleton").visible);
        verify(!findChild(card, "nameSkeleton").visible);
        verify(!findChild(card, "descriptionSkeleton").visible);
    }

    function test_clickEmitsClicked() {
        const card = createCard({});
        clickedSpy.clear();
        clickedSpy.target = card;
        mouseClick(card);
        compare(clickedSpy.count, 1);
    }
}
