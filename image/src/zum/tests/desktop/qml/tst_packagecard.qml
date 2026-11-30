// A package's card: its icon where its source has one, else a tile made from
// its id, the same color for the same id; and whether it's installed.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "PackageCard"
    when: windowShown
    width: 400
    height: 200

    Component {
        id: cardComponent
        PackageCard {}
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
        const tile = findChild(card, "tile");
        verify(tile.visible);
        compare(tile.color, card.tileColor("git"));
        verify(!findChild(card, "installed").visible);
    }

    function test_withAnIconShowsNoTile() {
        const card = createCard({ iconSource: "file:///icons/kate.png", isInstalled: true });
        verify(!findChild(card, "tile").visible);
        verify(findChild(card, "installed").visible);
    }

    function test_tileColorDependsOnlyOnTheId() {
        const card = createCard({});
        compare(card.tileColor("git"), card.tileColor("git"));
        verify(card.tileColor("git") !== card.tileColor("htop"));
    }
}
