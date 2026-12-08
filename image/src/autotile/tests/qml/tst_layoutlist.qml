// The layouts' list (src/qml/LayoutList.qml) and the symbols (src/qml/icons/).
import QtQuick
import QtTest
import com.brescaos.autotile

TestCase {
    id: testCase

    name: "LayoutList"
    when: windowShown

    readonly property var sampleLayouts: [
        { name: "binaryTree", label: "Binary tree", description: "Splits", icon: "layout-binary-tree-symbolic.svg" },
        { name: "master", label: "Master", description: "Stacks", icon: "layout-master-symbolic.svg" },
        { name: "grid", label: "Grid", description: "Rows", icon: "layout-grid-symbolic.svg" }
    ]

    // The parent's part: what's picked becomes current.
    Component {
        id: listComponent
        LayoutList {
            width: 400
            layouts: testCase.sampleLayouts
            current: "master"
            onPicked: name => current = name
        }
    }

    Component {
        id: iconComponent
        LayoutIcon {}
    }

    // Kirigami.Icon.valid is true even for a file that doesn't exist, so a
    // symbol's file is loaded as an image, whose status tells.
    Component {
        id: imageComponent
        Image {}
    }

    Component {
        id: autotileComponent
        AutotileLayout {}
    }

    SignalSpy {
        id: pickedSpy
        signalName: "picked"
    }

    function init() {
        pickedSpy.clear();
    }

    // The status of LayoutIcon's file, loaded as an image.
    function symbolStatus(file) {
        const icon = createTemporaryObject(iconComponent, testCase, { file });
        const image = createTemporaryObject(imageComponent, testCase, { source: icon.source });
        tryVerify(() => image.status !== Image.Loading && image.status !== Image.Null, 1000, file);
        return image.status;
    }

    function radioOf(card) {
        return card.contentItem.children[0];
    }

    function test_a_card_per_layout_the_current_one_selected() {
        const list = createTemporaryObject(listComponent, testCase);
        for (const layout of sampleLayouts) {
            const card = findChild(list, layout.name);
            verify(card, layout.name);
            compare(card.text, layout.label);
            compare(card.selected, layout.name === "master");
            compare(radioOf(card).checked, layout.name === "master");
        }
    }

    function test_clicking_a_card_picks_its_layout() {
        const list = createTemporaryObject(listComponent, testCase);
        pickedSpy.target = list;
        findChild(list, "grid").click();
        compare(pickedSpy.count, 1);
        compare(pickedSpy.signalArguments[0][0], "grid");
        verify(radioOf(findChild(list, "grid")).checked);
        verify(!radioOf(findChild(list, "master")).checked);
    }

    function test_after_a_click_on_its_radio_button_it_follows_the_current_layout_again() {
        const list = createTemporaryObject(listComponent, testCase);
        pickedSpy.target = list;
        const radio = radioOf(findChild(list, "grid"));
        radio.click();
        compare(pickedSpy.count, 1);
        compare(pickedSpy.signalArguments[0][0], "grid");
        verify(radio.checked);
        list.current = "master";
        verify(!radio.checked);
    }

    function test_every_symbol_loads() {
        const files = createTemporaryObject(autotileComponent, testCase).layouts.map(layout => layout.icon);
        files.push("layout-none-symbolic.svg");
        for (const file of files) {
            compare(symbolStatus(file), Image.Ready, file);
        }
        compare(symbolStatus("missing-symbolic.svg"), Image.Error);
    }
}
