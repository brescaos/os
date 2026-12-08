// A package's card: its icon, or a tile where its source has none, whether
// it's installed, its task's state while it's queued, a click that says so, and its skeleton.
import QtQuick
import QtTest
import org.kde.kirigami as Kirigami
import com.brescaos.zum

TestCase {
    id: testCase

    // An image the module has.
    readonly property string iconFile: "qrc:/qt/qml/com/brescaos/zum/desktop/qml/images/tool-mark.svg"

    name: "PackageCard"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 400
    height: 200

    Component {
        id: cardComponent
        PackageCard {}
    }

    SignalSpy {
        id: clickedSpy
        signalName: "clicked"
    }

    function createCard(properties) {
        const card = createTemporaryObject(cardComponent, testCase, Object.assign({
            packageId: "git",
            name: "git",
            description: "Distributed revision control system",
            iconSource: "",
            isInstalled: false,
            isQueued: false,
            taskAction: TaskQueue.Install,
            isTaskRunning: false,
            taskPercent: -1,
        }, properties));
        verify(card, "PackageCard.qml didn't load");
        return card;
    }

    function test_withoutAnIconShowsATile() {
        const card = createCard({});
        verify(findChild(card, "tile").visible);
        verify(!findChild(card, "installed").visible);
        verify(!findChild(card, "task").visible);
    }

    function test_withAnIconShowsNoTile() {
        const card = createCard({ iconSource: testCase.iconFile, isInstalled: true });
        tryVerify(() => !findChild(card, "tile").visible);
        verify(findChild(card, "installed").visible);
    }

    function test_skeletonShowsAShapeForEachPart() {
        const card = createCard({ isSkeleton: true });
        verify(findChild(card, "iconSkeleton").visible);
        verify(findChild(card, "nameSkeleton").visible);
        verify(findChild(card, "descriptionSkeleton").visible);
        verify(!findChild(card, "tile").visible);
        verify(!findChild(card, "installed").visible);
        verify(!findChild(card, "task").visible);
    }

    function test_waitingTaskShowsWaiting() {
        const card = createCard({ isQueued: true });
        verify(findChild(card, "task").visible);
        compare(findChild(card, "task").text, "Waiting");
        verify(!findChild(card, "installed").visible);
    }

    function test_runningInstallShowsItsPercent() {
        const card = createCard({ isQueued: true, isTaskRunning: true, taskPercent: 40 });
        compare(findChild(card, "task").text, "Installing 40%");
    }

    function test_runningInstallWithoutAPercent() {
        const card = createCard({ isQueued: true, isTaskRunning: true });
        compare(findChild(card, "task").text, "Installing");
    }

    function test_runningUninstallHidesInstalled() {
        const card = createCard({ isInstalled: true, isQueued: true, isTaskRunning: true,
                                  taskAction: TaskQueue.Uninstall, taskPercent: 50 });
        compare(findChild(card, "task").text, "Uninstalling 50%");
        verify(!findChild(card, "installed").visible);
    }

    function test_runningUninstallWithoutAPercent() {
        const card = createCard({ isInstalled: true, isQueued: true, isTaskRunning: true,
                                  taskAction: TaskQueue.Uninstall });
        compare(findChild(card, "task").text, "Uninstalling");
    }

    function test_waitingUninstallShowsWaiting() {
        const card = createCard({ isInstalled: true, isQueued: true, taskAction: TaskQueue.Uninstall });
        compare(findChild(card, "task").text, "Waiting");
        verify(!findChild(card, "installed").visible);
    }

    function test_skeletonShowsNoTask() {
        const card = createCard({ isSkeleton: true, isQueued: true });
        verify(!findChild(card, "task").visible);
    }

    function test_cardShowsNoSkeleton() {
        const card = createCard({});
        verify(!findChild(card, "iconSkeleton").visible);
        verify(!findChild(card, "nameSkeleton").visible);
        verify(!findChild(card, "descriptionSkeleton").visible);
    }

    function test_clickEmitsClicked() {
        const card = createCard({});
        clickedSpy.clear();
        clickedSpy.target = card;
        mouseClick(card);
        compare(clickedSpy.count, 1);
    }

    function test_nameElidesBeforeTheBadge() {
        const card = createCard({ width: 400,
                                  name: "An application with a very long name indeed",
                                  isQueued: true, isTaskRunning: true, taskPercent: 100 });
        const badge = findChild(card, "task");
        tryVerify(() => findChild(card, "name").truncated);
        verify(!findChild(badge, "badgeText").truncated);
        tryCompare(badge, "width", badge.implicitWidth);
        verify(badge.mapToItem(card, badge.width, 0).x <= card.width);
    }

    function test_badgeElidesOnceTheNameIsAtItsMinimum() {
        const card = createCard({ width: 150,
                                  name: "An application with a very long name indeed",
                                  isQueued: true, isTaskRunning: true, taskPercent: 100 });
        const badge = findChild(card, "task");
        tryCompare(findChild(card, "name"), "width", Kirigami.Units.gridUnit * 3);
        tryVerify(() => findChild(badge, "badgeText").truncated);
        verify(badge.mapToItem(card, badge.width, 0).x <= card.width);
    }

    function test_installedFitsTheNarrowestCard() {
        const card = createCard({ width: Kirigami.Units.gridUnit * 14,
                                  name: "An application with a very long name indeed",
                                  isInstalled: true });
        const badge = findChild(card, "installed");
        tryVerify(() => findChild(card, "name").truncated);
        verify(!findChild(badge, "badgeText").truncated);
        verify(badge.mapToItem(card, badge.width, 0).x <= card.width);
    }
}
