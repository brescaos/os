// A row of what's installed: a click that says so, and its skeleton, a shape
// for each part, which takes no clicks.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "InstalledRow"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 600
    height: 200

    Component {
        id: rowComponent
        InstalledRow {
            width: testCase.width
        }
    }

    SignalSpy {
        id: clickedSpy
        signalName: "clicked"
    }

    function createRow(properties) {
        const row = createTemporaryObject(rowComponent, testCase, Object.assign({
            source: "brew",
            packageId: "git",
            name: "git",
            version: "2.47.0",
            iconSource: "",
            maximumContentWidth: 500,
        }, properties));
        verify(row, "InstalledRow.qml didn't load");
        return row;
    }

    function test_rowShowsNoSkeleton() {
        const row = createRow({});
        verify(findChild(row, "remove").visible);
        for (const part of ["iconSkeleton", "nameSkeleton", "kindSkeleton", "removeSkeleton"]) {
            verify(!findChild(row, part).visible, part);
        }
    }

    function test_skeletonShowsAShapeForEachPart() {
        const row = createRow({ isSkeleton: true });
        verify(!findChild(row, "remove").visible);
        for (const part of ["iconSkeleton", "nameSkeleton", "kindSkeleton", "removeSkeleton"]) {
            verify(findChild(row, part).visible, part);
        }
    }

    function test_clickEmitsClicked() {
        const row = createRow({});
        clickedSpy.clear();
        clickedSpy.target = row;
        mouseClick(row);
        compare(clickedSpy.count, 1);
    }

    function test_skeletonTakesNoClicks() {
        const row = createRow({ isSkeleton: true });
        clickedSpy.clear();
        clickedSpy.target = row;
        mouseClick(row);
        compare(clickedSpy.count, 0);
    }
}
