// A row of what's installed: a click that says so, and its skeleton, a shape
// for each part, which takes no clicks; Uninstall asks for it, and while
// that's queued a progress bar takes its place.
import QtQuick
import QtQuick.Layouts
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

    SignalSpy {
        id: uninstallSpy
        signalName: "uninstallRequested"
    }

    function createRow(properties) {
        const row = createTemporaryObject(rowComponent, testCase, Object.assign({
            source: "brew",
            packageId: "git",
            name: "git",
            version: "2.47.0",
            iconSource: "",
            isQueued: false,
            taskPercent: -1,
            maximumContentWidth: 500,
        }, properties));
        verify(row, "InstalledRow.qml didn't load");
        return row;
    }

    function test_rowShowsNoSkeleton() {
        const row = createRow({});
        verify(findChild(row, "remove").visible);
        verify(!findChild(row, "removeProgress").visible);
        for (const part of ["iconSkeleton", "nameSkeleton", "kindSkeleton", "removeSkeleton"]) {
            verify(!findChild(row, part).visible, part);
        }
    }

    function test_skeletonShowsAShapeForEachPart() {
        const row = createRow({ isSkeleton: true });
        verify(!findChild(row, "remove").visible);
        verify(!findChild(row, "removeProgress").visible);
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

    function test_queuedShowsItsProgress() {
        const row = createRow({ isQueued: true, taskPercent: 40 });
        const progress = findChild(row, "removeProgress");
        verify(progress.visible);
        verify(!progress.indeterminate);
        compare(progress.value, 40);
        compare(progress.Layout.preferredWidth, findChild(row, "remove").implicitWidth);
        verify(!findChild(row, "remove").visible);
    }

    function test_queuedIndeterminate() {
        const row = createRow({ isQueued: true });
        const progress = findChild(row, "removeProgress");
        verify(progress.visible);
        verify(progress.indeterminate);
    }

    function test_uninstallAsksForIt() {
        const row = createRow({});
        clickedSpy.clear();
        uninstallSpy.clear();
        clickedSpy.target = row;
        uninstallSpy.target = row;
        mouseClick(findChild(row, "remove"));
        compare(uninstallSpy.count, 1);
        compare(clickedSpy.count, 0);
    }
}
