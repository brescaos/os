// A package's pages: titled as the package, with what the card that opens
// them has and its actions; a terminal tool's marked as one, and an app's
// not, which has its screenshots and permissions instead; skeletons while
// it loads.
import QtQuick
import QtTest
import com.brescaos.zum

TestCase {
    id: testCase

    name: "PackagePage"
    when: windowShown
    // TestCase is invisible by default, and so would be what it creates.
    visible: true
    width: 800
    height: 600

    Component {
        id: appPageComponent
        AppPage {}
    }

    Component {
        id: toolPageComponent
        ToolPage {}
    }

    function createPage(component, properties) {
        const page = createTemporaryObject(component, testCase, properties);
        verify(page, "the page didn't load");
        return page;
    }

    function test_appPage() {
        const page = createPage(appPageComponent, {
            source: "flatpak",
            packageId: "org.example.Missing",
            name: "Missing",
            description: "An app no remote has",
            iconSource: "",
        });
        compare(page.title, "Missing");
        compare(page.details.packageId, "org.example.Missing");
        compare(page.details.installQueue, InstallQueue);
        verify(!findChild(page, "kind").visible);
        verify(findChild(page, "screenshots"));
        verify(findChild(page, "permissions"));
        verify(findChild(page, "actions"));
        // Not known to be installed: the badge keeps its room, transparent.
        const status = findChild(page, "status");
        verify(status.visible);
        compare(status.opacity, 0);
    }

    function test_skeletonsWhileLoading() {
        const page = createPage(toolPageComponent, {
            source: "brew",
            packageId: "missing",
            name: "missing",
            description: "A formula Homebrew doesn't have",
            iconSource: "",
        });
        compare(findChild(page, "statusSkeleton").visible, page.details.isLoading);
        compare(findChild(page, "columnsSkeleton").visible, page.details.isLoading);
        tryVerify(() => !page.details.isLoading);
        verify(!findChild(page, "statusSkeleton").visible);
        verify(!findChild(page, "columnsSkeleton").visible);
    }

    function test_toolPage() {
        const page = createPage(toolPageComponent, {
            source: "brew",
            packageId: "missing",
            name: "missing",
            description: "A formula Homebrew doesn't have",
            iconSource: "",
        });
        compare(page.title, "missing");
        compare(page.details.source, "brew");
        verify(findChild(page, "kind").visible);
        verify(!findChild(page, "screenshots"));
        verify(!findChild(page, "permissions"));
        verify(findChild(page, "actions"));
    }
}
