// A row of what's installed: a click that says so, and its skeleton, a shape
// for each part, which takes no clicks; Uninstall asks for it, and while
// that's queued its progress takes its place, wider, and its Cancel asks for it.
import QtQuick
import QtQuick.Layouts
import QtTest
import org.kde.kirigami as Kirigami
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

    SignalSpy {
        id: cancelSpy
        signalName: "cancelRequested"
    }

    function createRow(properties) {
        const row = createTemporaryObject(rowComponent, testCase, Object.assign({
            source: "brew",
            packageId: "git",
            name: "git",
            version: "2.47.0",
            iconSource: "",
            isQueued: false,
            isTaskRunning: false,
            isTaskCancellable: false,
            taskPercent: -1,
            maximumContentWidth: 500,
        }, properties));
        verify(row, "InstalledRow.qml didn't load");
        return row;
    }

    function test_rowShowsNoSkeleton() {
        const row = createRow({});
        verify(findChild(row, "remove").visible);
        verify(!findChild(row, "taskProgress").visible);
        for (const part of ["iconSkeleton", "nameSkeleton", "kindSkeleton", "removeSkeleton"]) {
            verify(!findChild(row, part).visible, part);
        }
    }

    function test_skeletonShowsAShapeForEachPart() {
        const row = createRow({ isSkeleton: true });
        verify(!findChild(row, "remove").visible);
        verify(!findChild(row, "taskProgress").visible);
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

    function test_queuedWaiting() {
        const row = createRow({ isQueued: true, isTaskCancellable: true });
        const progress = findChild(row, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Waiting");
        verify(findChild(progress, "cancel").visible);
        verify(progress.width > findChild(row, "remove").implicitWidth);
        verify(!findChild(row, "remove").visible);
    }

    function test_waitingForItsZum() {
        const row = createRow({ isQueued: true });
        const progress = findChild(row, "taskProgress");
        compare(findChild(progress, "state").text, "Waiting");
        verify(!findChild(progress, "cancel").visible);
    }

    function test_uninstallingShowsItsProgress() {
        const row = createRow({ isQueued: true, isTaskRunning: true, taskPercent: 40 });
        const progress = findChild(row, "taskProgress");
        compare(findChild(progress, "state").text, "Uninstalling");
        compare(findChild(progress, "bar").value, 40);
        verify(!findChild(progress, "cancel").visible);
    }

    function test_cancelAsksForIt() {
        const row = createRow({ isQueued: true, isTaskCancellable: true });
        clickedSpy.clear();
        cancelSpy.clear();
        clickedSpy.target = row;
        cancelSpy.target = row;
        mouseClick(findChild(row, "cancel"));
        compare(cancelSpy.count, 1);
        compare(clickedSpy.count, 0);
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

    function test_progressAtMostTenGridUnits() {
        const row = createRow({ isQueued: true });
        const progress = findChild(row, "taskProgress");
        tryCompare(progress, "width", Kirigami.Units.gridUnit * 10);
    }
}
