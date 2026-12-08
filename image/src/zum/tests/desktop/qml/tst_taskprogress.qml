// A task's progress: its state, its percent once it runs with one, a bar
// empty while it waits and indeterminate while it runs without a percent,
// and Cancel, centered on the bar, which asks for it while the task waits in
// the queue and hides once its zum starts, its room kept.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "TaskProgress"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 400
    height: 100

    Component {
        id: progressComponent
        TaskProgress {
            width: testCase.width
        }
    }

    SignalSpy {
        id: cancelSpy
        signalName: "cancelRequested"
    }

    function createProgress(properties) {
        const progress = createTemporaryObject(progressComponent, testCase, Object.assign({
            action: TaskQueue.Install,
            isRunning: false,
            isCancellable: true,
            percent: -1,
        }, properties));
        verify(progress, "TaskProgress.qml didn't load");
        return progress;
    }

    function test_cancelCenteredOnTheBar() {
        const progress = createProgress({});
        const bar = findChild(progress, "bar");
        const cancel = findChild(progress, "cancel");
        const centerOf = item => item.mapToItem(progress, 0, item.height / 2).y;
        tryVerify(() => bar.height > 0 && cancel.height > 0 && Math.abs(centerOf(cancel) - centerOf(bar)) <= 1,
                  5000, "Cancel isn't centered on the bar");
        verify(centerOf(bar) > findChild(progress, "state").height);
    }

    function test_waiting() {
        const progress = createProgress({});
        compare(findChild(progress, "state").text, "Waiting");
        verify(!findChild(progress, "percent").visible);
        const bar = findChild(progress, "bar");
        verify(!bar.indeterminate);
        compare(bar.value, 0);
        verify(findChild(progress, "cancel").visible);
    }

    function test_waitingForItsZum() {
        const progress = createProgress({ isCancellable: false });
        compare(findChild(progress, "state").text, "Waiting");
        const bar = findChild(progress, "bar");
        verify(!bar.indeterminate);
        compare(bar.value, 0);
        verify(!findChild(progress, "cancel").visible);
    }

    function test_installingWithoutAPercent() {
        const progress = createProgress({ isRunning: true, isCancellable: false });
        compare(findChild(progress, "state").text, "Installing");
        verify(!findChild(progress, "percent").visible);
        verify(findChild(progress, "bar").indeterminate);
        verify(!findChild(progress, "cancel").visible);
    }

    function test_installingItsPercent() {
        const progress = createProgress({ isRunning: true, isCancellable: false, percent: 40 });
        const percent = findChild(progress, "percent");
        verify(percent.visible);
        compare(percent.text, "40%");
        const bar = findChild(progress, "bar");
        verify(!bar.indeterminate);
        compare(bar.value, 40);
    }

    function test_uninstalling() {
        const progress = createProgress({ action: TaskQueue.Uninstall, isRunning: true, isCancellable: false });
        compare(findChild(progress, "state").text, "Uninstalling");
    }

    function test_cancelWhileWaiting() {
        const progress = createProgress({});
        cancelSpy.clear();
        cancelSpy.target = progress;
        mouseClick(findChild(progress, "cancel"));
        compare(cancelSpy.count, 1);
    }

    function test_cancelHidesOnceStartedWithoutMovingTheBar() {
        const progress = createProgress({});
        const bar = findChild(progress, "bar");
        verify(waitForPolish(bar.parent));
        const barWidth = bar.width;
        verify(barWidth > 0);

        progress.isCancellable = false;
        verify(!findChild(progress, "cancel").visible);
        verify(waitForPolish(bar.parent));
        compare(bar.width, barWidth);
    }
}
