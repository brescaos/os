// A package's actions: a skeleton while it isn't known whether it's installed,
// then Install if it isn't, Uninstall if it is; each asks for its task, and
// while that's queued its progress takes the button's place, at most as wide
// as it's given, with its state, and its Cancel asks to take it out of the
// queue.
import QtQuick
import QtQuick.Layouts
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "PackageActions"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 400
    height: 100

    Component {
        id: actionsComponent
        PackageActions {}
    }

    // As on its page: in a row, after a spacer that takes what's left.
    Component {
        id: inRowComponent
        RowLayout {
            Item {
                Layout.fillWidth: true
            }

            PackageActions {
                isLoading: false
                isInstalled: false
                isQueued: true
                taskAction: TaskQueue.Install
                isTaskRunning: false
                isTaskCancellable: true
                taskPercent: -1
                progressWidth: 300
            }
        }
    }

    Component {
        id: spyComponent
        SignalSpy {}
    }

    function createActions(isLoading, isInstalled, isQueued = false, taskPercent = -1, isTaskRunning = false, taskAction = TaskQueue.Install, isTaskCancellable = isQueued && !isTaskRunning) {
        const actions = createTemporaryObject(actionsComponent, testCase, {
            isLoading: isLoading,
            isInstalled: isInstalled,
            isQueued: isQueued,
            taskPercent: taskPercent,
            isTaskRunning: isTaskRunning,
            isTaskCancellable: isTaskCancellable,
            taskAction: taskAction,
            progressWidth: 300,
        });
        verify(actions, "PackageActions.qml didn't load");
        return actions;
    }

    function test_whileLoadingASkeleton() {
        const actions = createActions(true, false);
        verify(findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "taskProgress").visible);
    }

    function test_notInstalledInstall() {
        const actions = createActions(false, false);
        verify(findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "taskProgress").visible);
    }

    function test_installedUninstall() {
        const actions = createActions(false, true);
        verify(findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "taskProgress").visible);
    }

    function test_queuedWaiting() {
        const actions = createActions(false, false, true, -1);
        const progress = findChild(actions, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Waiting");
        verify(findChild(progress, "cancel").visible);
        tryCompare(progress, "width", 300);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_waitingForItsZum() {
        const actions = createActions(false, false, true, -1, false, TaskQueue.Install, false);
        const progress = findChild(actions, "taskProgress");
        compare(findChild(progress, "state").text, "Waiting");
        verify(!findChild(progress, "cancel").visible);
    }

    function test_progressAtMostItsWidthInAWideRow() {
        const row = createTemporaryObject(inRowComponent, testCase, { width: 1000 });
        verify(row, "PackageActions.qml didn't load");
        const progress = findChild(row, "taskProgress");
        tryCompare(progress, "width", 300);
        tryVerify(() => Math.abs(progress.mapToItem(row, progress.width, 0).x - row.width) <= 1,
                  5000, "the progress isn't at the row's right end");
    }

    function test_progressShrinksInANarrowRow() {
        const row = createTemporaryObject(inRowComponent, testCase, { width: 150 });
        verify(row, "PackageActions.qml didn't load");
        const progress = findChild(row, "taskProgress");
        const cancel = findChild(row, "cancel");
        tryVerify(() => progress.width > 0 && progress.width <= 150, 5000, "the progress doesn't shrink");
        tryVerify(() => cancel.width > 0 && cancel.mapToItem(row, cancel.width, 0).x <= row.width + 0.5,
                  5000, "Cancel doesn't fit in the row");
    }

    function test_installingItsPercent() {
        const actions = createActions(false, false, true, 40, true);
        const progress = findChild(actions, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Installing");
        compare(findChild(progress, "percent").text, "40%");
        compare(findChild(progress, "bar").value, 40);
        verify(!findChild(progress, "cancel").visible);
    }

    function test_queuedWhileLoading() {
        const actions = createActions(true, false, true, -1);
        verify(findChild(actions, "taskProgress").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_installAsksForIt() {
        const actions = createActions(false, false);
        const spy = createTemporaryObject(spyComponent, testCase, { target: actions, signalName: "installRequested" });
        mouseClick(findChild(actions, "install"));
        compare(spy.count, 1);
    }

    function test_queuedToUninstall() {
        const actions = createActions(false, true, true, -1, true, TaskQueue.Uninstall);
        const progress = findChild(actions, "taskProgress");
        verify(progress.visible);
        compare(findChild(progress, "state").text, "Uninstalling");
        verify(findChild(progress, "bar").indeterminate);
        tryCompare(progress, "width", 300);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_uninstallAsksForIt() {
        const actions = createActions(false, true);
        const spy = createTemporaryObject(spyComponent, testCase, { target: actions, signalName: "uninstallRequested" });
        mouseClick(findChild(actions, "uninstall"));
        compare(spy.count, 1);
    }

    function test_cancelAsksForIt() {
        const actions = createActions(false, false, true, -1);
        const spy = createTemporaryObject(spyComponent, testCase, { target: actions, signalName: "cancelRequested" });
        mouseClick(findChild(actions, "cancel"));
        compare(spy.count, 1);
    }
}
