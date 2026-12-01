# zum, BrescaOS's software manager (README.md). Built by
# image/Containerfile's zum-build stage, by the development VM's hot reload
# and, with its tests, by make check-zum.
cmake_minimum_required(VERSION 3.22)

project(zum LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# The tests only with -DBUILD_TESTING=ON (scripts/check_zum.sh): the image
# and the hot reload don't build them.
set(BUILD_TESTING OFF CACHE BOOL "Build the tests")

find_package(ECM 6.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Concurrent Quick QuickControls2 Widgets)
find_package(KF6 6.0 REQUIRED COMPONENTS CoreAddons I18n XmlGui)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

add_compile_definitions(TRANSLATION_DOMAIN="zum")

# zum --version prints it; a new version configures again.
file(STRINGS VERSION.txt ZUM_VERSION LIMIT_COUNT 1)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION.txt)

# The library: what zum does, for its command line and, later, its app.
add_library(zum-core STATIC
    lib/core/command.cpp
    lib/core/featured.cpp
    lib/core/info.cpp
    lib/core/installed.cpp
    lib/core/job.cpp
    lib/core/search.cpp
    lib/core/settings.cpp
    lib/sources/brew/checks.cpp
    lib/sources/brew/jobs/analytics.cpp
    lib/sources/brew/jobs/info.cpp
    lib/sources/brew/jobs/install.cpp
    lib/sources/brew/jobs/installformula.cpp
    lib/sources/brew/jobs/job.cpp
    lib/sources/brew/jobs/listfeatured.cpp
    lib/sources/brew/jobs/listinstalled.cpp
    lib/sources/brew/jobs/search.cpp
    lib/sources/brew/jobs/uninstall.cpp
    lib/sources/brew/jobs/uninstallformula.cpp
    lib/sources/brew/jobs/update.cpp
    lib/sources/brew/sandbox.cpp
    lib/sources/flatpak/apps.cpp
    lib/sources/flatpak/jobs/info.cpp
    lib/sources/flatpak/jobs/install.cpp
    lib/sources/flatpak/jobs/listfeatured.cpp
    lib/sources/flatpak/jobs/listinstalled.cpp
    lib/sources/flatpak/jobs/search.cpp
    lib/sources/flatpak/jobs/uninstall.cpp
    lib/sources/flatpak/jobs/update.cpp
    lib/sources/flatpak/unit.cpp)
set_target_properties(zum-core PROPERTIES AUTOMOC ON)
target_link_libraries(zum-core PUBLIC Qt6::Core KF6::CoreAddons PRIVATE Qt6::Concurrent KF6::I18n)

# The command line but its main(), for its tests too.
add_library(zum-cli STATIC
    cli/commandline.cpp
    cli/info/info.cpp
    cli/install/install.cpp
    cli/progress.cpp
    cli/search/search.cpp
    cli/sources.cpp
    cli/source/disable/disable.cpp
    cli/source/enable/enable.cpp
    cli/source/install/install.cpp
    cli/source/source.cpp
    cli/source/uninstall/uninstall.cpp
    cli/terminal.cpp
    cli/uninstall/uninstall.cpp
    cli/update/update.cpp)
set_target_properties(zum-cli PROPERTIES AUTOMOC ON)
target_link_libraries(zum-cli PUBLIC zum-core PRIVATE KF6::I18n)

add_executable(zum cli/main.cpp)
target_compile_definitions(zum PRIVATE ZUM_VERSION="${ZUM_VERSION}")
target_link_libraries(zum PRIVATE zum-cli KF6::I18n)
install(TARGETS zum RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES systemd/var-opt-linuxbrew.mount systemd/zum-update.service systemd/zum-update.timer DESTINATION lib/systemd/system)
# brew, the shim the installation links in /usr/local/bin, and Homebrew's
# profile, which does nothing without it.
install(PROGRAMS brew/brew DESTINATION libexec/zum)
install(FILES brew/homebrew.sh DESTINATION ${KDE_INSTALL_SYSCONFDIR}/profile.d)
# The packages zum-desktop's Explore page shows.
install(FILES config/featured.conf DESTINATION ${KDE_INSTALL_DATADIR}/zum)
install(FILES cli/completion.bash DESTINATION ${KDE_INSTALL_DATADIR}/bash-completion/completions RENAME zum)

# The app, zum-desktop, but its main(): its QML module, compiled in, for its
# tests too. Its .desktop comes translated from image/build/compile_translations.sh.
qt_add_library(zum-desktop-ui STATIC)
set_target_properties(zum-desktop-ui PROPERTIES AUTOMOC ON)
qt_add_qml_module(zum-desktop-ui
    URI com.brescaos.zum
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/com/brescaos/zum
    VERSION 1.0
    SOURCES
        desktop/aboutdialog.cpp
        desktop/aboutdialog.h
        desktop/featuredmodel.cpp
        desktop/featuredmodel.h
        desktop/installedmodel.cpp
        desktop/installedmodel.h
        desktop/packagedetails.cpp
        desktop/packagedetails.h
    QML_FILES
        desktop/qml/Main.qml
        desktop/qml/ContentPage.qml
        desktop/qml/ExplorePage.qml
        desktop/qml/InstalledPage.qml
        desktop/qml/UpdatesPage.qml
        desktop/qml/CategoryPage.qml
        desktop/qml/PackageCard.qml
        desktop/qml/InstalledRow.qml
        desktop/qml/PackageIcon.qml
        desktop/qml/Badge.qml
        desktop/qml/PackagePage.qml
        desktop/qml/AppPage.qml
        desktop/qml/PackageActions.qml
        desktop/qml/ToolPage.qml
        desktop/qml/Screenshots.qml
        desktop/qml/Skeleton.qml
        desktop/qml/Permissions.qml
    RESOURCES
        desktop/qml/tool-mark.svg
)
# The QML type registration Qt generates includes its headers by their names.
target_include_directories(zum-desktop-ui PRIVATE desktop)
target_link_libraries(zum-desktop-ui PUBLIC zum-core Qt6::Quick Qt6::Widgets KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::XmlGui)

add_executable(zum-desktop desktop/main.cpp)
target_compile_definitions(zum-desktop PRIVATE ZUM_VERSION="${ZUM_VERSION}")
target_link_libraries(zum-desktop PRIVATE zum-desktop-ui zum-desktop-uiplugin Qt6::QuickControls2 Qt6::Widgets)
install(TARGETS zum-desktop RUNTIME DESTINATION ${KDE_INSTALL_BINDIR})
install(FILES desktop/com.brescaos.zum.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
