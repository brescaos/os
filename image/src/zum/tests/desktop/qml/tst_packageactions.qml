// A package's actions: a skeleton while it isn't known whether it's installed,
// then Install if it isn't, Uninstall if it is.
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

    function createActions(isLoading, isInstalled) {
        const actions = createTemporaryObject(actionsComponent, testCase, { isLoading: isLoading, isInstalled: isInstalled });
        verify(actions, "PackageActions.qml didn't load");
        return actions;
    }

    function test_whileLoadingASkeleton() {
        const actions = createActions(true, false);
        verify(findChild(actions, "actionsSkeleton").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
    }

    function test_notInstalledInstall() {
        const actions = createActions(false, false);
        verify(findChild(actions, "install").visible);
        verify(!findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }

    function test_installedUninstall() {
        const actions = createActions(false, true);
        verify(findChild(actions, "uninstall").visible);
        verify(!findChild(actions, "install").visible);
        verify(!findChild(actions, "actionsSkeleton").visible);
    }
}
