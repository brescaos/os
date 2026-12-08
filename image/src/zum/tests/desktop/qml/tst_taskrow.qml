// A task's row: its kind and version, its progress, with its state, an
// install's or an uninstall's, and a click that says so; its Cancel asks
// for it, not for the row's click.
import QtQuick
import QtTest
import org.kde.kirigami as Kirigami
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

    SignalSpy {
        id: cancelSpy
        signalName: "cancelRequested"
    }

    function createRow(properties) {
        const row = createTemporaryObject(rowComponent, testCase, Object.assign({
            source: "flatpak",
            packageId: "org.kde.kate",
            name: "Kate",
            version: "",
            iconSource: "",
            taskAction: TaskQueue.Install,
            isRunning: true,
            isCancellable: false,
            percent: -1,
        }, properties));
        verify(row, "TaskRow.qml didn't load");
        return row;
    }

    function test_runningShowsItsProgress() {
        const row = createRow({ percent: 40 });
        const progress = findChild(row, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Installing");
        compare(findChild(progress, "bar").value, 40);
        verify(!findChild(progress, "cancel").visible);
    }

    function test_waitingSaysSo() {
        const row = createRow({ isRunning: false, isCancellable: true });
        const progress = findChild(row, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Waiting");
        verify(findChild(progress, "cancel").visible);
    }

    function test_waitingForItsZum() {
        const row = createRow({ isRunning: false });
        const progress = findChild(row, "taskProgress");
        compare(findChild(progress, "state").text, "Waiting");
        verify(!findChild(progress, "cancel").visible);
    }

    function test_cancelAsksForIt() {
        const row = createRow({ isRunning: false, isCancellable: true });
        clickedSpy.clear();
        cancelSpy.clear();
        clickedSpy.target = row;
        cancelSpy.target = row;
        mouseClick(findChild(row, "cancel"));
        compare(cancelSpy.count, 1);
        compare(clickedSpy.count, 0);
    }

    function test_kindIsItsSources() {
        compare(findChild(createRow({}), "kind").text, "App");
        const tool = createRow({ source: "brew", packageId: "git", name: "git" });
        compare(findChild(tool, "kind").text, "Terminal tool");
    }

    function test_versionAfterTheKind() {
        compare(findChild(createRow({ version: "24.08.1" }), "kind").text, "App · 24.08.1");
    }

    function test_uninstallSaysSo() {
        const row = createRow({ taskAction: TaskQueue.Uninstall });
        compare(findChild(findChild(row, "taskProgress"), "state").text, "Uninstalling");
    }

    function test_clickEmitsClicked() {
        const row = createRow({});
        clickedSpy.clear();
        clickedSpy.target = row;
        mouseClick(row);
        compare(clickedSpy.count, 1);
    }

    function test_progressAtMostTenGridUnits() {
        const row = createRow({});
        const progress = findChild(row, "taskProgress");
        tryCompare(progress, "width", Kirigami.Units.gridUnit * 10);
    }
}
