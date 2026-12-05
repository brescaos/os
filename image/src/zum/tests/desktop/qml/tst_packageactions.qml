// A package's actions: a skeleton while it isn't known whether it's installed,
// then Install if it isn't, Uninstall if it is; while it's queued, a progress
// bar in Install's place, indeterminate until it has a percent.
import QtQuick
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

    Component {
        id: spyComponent
        SignalSpy {}
    }

    function createActions(isLoading, isInstalled, isQueued = false, installPercent = -1) {
        const actions = createTemporaryObject(actionsComponent, testCase, {
            isLoading: isLoading,
            isInstalled: isInstalled,
            isQueued: isQueued,
            installPercent: installPercent,
        });
        verify(actions, "PackageActions.qml didn't load");
        return actions;
    }

    function test_whileLoadingASkeleton() {
        const actions = createActions(true, false);
        verify(findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "installProgress").visible);
    }

    function test_notInstalledInstall() {
        const actions = createActions(false, false);
        verify(findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "installProgress").visible);
    }

    function test_installedUninstall() {
        const actions = createActions(false, true);
        verify(findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "installProgress").visible);
    }

    function test_queuedIndeterminate() {
        const actions = createActions(false, false, true, -1);
        const progress = findChild(actions, "installProgress");
        verify(progress.visible);
        verify(progress.indeterminate);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_installingItsPercent() {
        const actions = createActions(false, false, true, 40);
        const progress = findChild(actions, "installProgress");
        verify(progress.visible);
        verify(!progress.indeterminate);
        compare(progress.value, 40);
    }

    function test_queuedWhileLoading() {
        const actions = createActions(true, false, true, -1);
        verify(findChild(actions, "installProgress").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_installAsksForIt() {
        const actions = createActions(false, false);
        const spy = createTemporaryObject(spyComponent, testCase, { target: actions, signalName: "installRequested" });
        mouseClick(findChild(actions, "install"));
        compare(spy.count, 1);
    }
}
