// An app's page, Flatpak's: what every package's page shows
// (PackagePage.qml), its screenshots under the header, and its permissions
// above the fields.
import QtQuick.Layouts

PackagePage {
    id: page

    sections: Screenshots {
        Layout.fillWidth: true
        isLoading: page.details.isLoading
        urls: page.details.screenshots
    }
    asideSections: Permissions {
        Layout.fillWidth: true
    }
}
