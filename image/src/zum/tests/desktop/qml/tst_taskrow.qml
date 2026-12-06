// An install on the Installed page: its kind, a progress bar while it runs,
// indeterminate until its percent is known, "Waiting" in its place while it
// waits, and a click that says so.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "TaskRow"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 600
    height: 200

    Component {
        id: rowComponent
        TaskRow {
            width: testCase.width
        }
    }

    SignalSpy {
        id: clickedSpy
        signalName: "clicked"
    }

    function createRow(properties) {
        const row = createTemporaryObject(rowComponent, testCase, Object.assign({
            source: "flatpak",
            packageId: "org.kde.kate",
            name: "Kate",
            iconSource: "",
            isRunning: true,
            percent: -1,
        }, properties));
        verify(row, "TaskRow.qml didn't load");
        return row;
    }

    function test_runningShowsItsPercent() {
        const row = createRow({ percent: 40 });
        const progress = findChild(row, "taskProgress");
        verify(progress.visible);
        verify(!progress.indeterminate);
        compare(progress.value, 40);
        verify(!findChild(row, "waiting").visible);
    }

    function test_runningIsIndeterminateUntilItsPercent() {
        const row = createRow({});
        const progress = findChild(row, "taskProgress");
        verify(progress.visible);
        verify(progress.indeterminate);
    }

    function test_waitingSaysSo() {
        const row = createRow({ isRunning: false });
        verify(!findChild(row, "taskProgress").visible);
        const waiting = findChild(row, "waiting");
        verify(waiting.visible);
        compare(waiting.text, "Waiting");
    }

    function test_kindIsItsSources() {
        compare(findChild(createRow({}), "kind").text, "App");
        const tool = createRow({ source: "brew", packageId: "git", name: "git" });
        compare(findChild(tool, "kind").text, "Terminal tool");
    }

    function test_clickEmitsClicked() {
        const row = createRow({});
        clickedSpy.clear();
        clickedSpy.target = row;
        mouseClick(row);
        compare(clickedSpy.count, 1);
    }
}
