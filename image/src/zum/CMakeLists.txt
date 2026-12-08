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
    lib/core/invokinguser.cpp
    lib/core/job.cpp
    lib/core/settings.cpp
    lib/jobs/infojob.cpp
    lib/jobs/listfeaturedjob.cpp
    lib/jobs/listinstalledjob.cpp
    lib/jobs/searchjob.cpp
    lib/packages/featuredlist.cpp
    lib/packages/ranking.cpp
    lib/sources/brew/brewsource.cpp
    lib/sources/brew/checks.cpp
    lib/sources/brew/jobs/analyticsjob.cpp
    lib/sources/brew/jobs/infojob.cpp
    lib/sources/brew/jobs/installformulajob.cpp
    lib/sources/brew/jobs/installjob.cpp
    lib/sources/brew/jobs/job.cpp
    lib/sources/brew/jobs/listfeaturedjob.cpp
    lib/sources/brew/jobs/listinstalledjob.cpp
    lib/sources/brew/jobs/searchjob.cpp
    lib/sources/brew/jobs/uninstallformulajob.cpp
    lib/sources/brew/jobs/uninstalljob.cpp
    lib/sources/brew/jobs/updatejob.cpp
    lib/sources/brew/sandbox.cpp
    lib/sources/flatpak/appsparser.cpp
    lib/sources/flatpak/flatpaksource.cpp
    lib/sources/flatpak/jobs/infojob.cpp
    lib/sources/flatpak/jobs/installjob.cpp
    lib/sources/flatpak/jobs/listfeaturedjob.cpp
    lib/sources/flatpak/jobs/listinstalledjob.cpp
    lib/sources/flatpak/jobs/searchjob.cpp
    lib/sources/flatpak/jobs/uninstalljob.cpp
    lib/sources/flatpak/jobs/updatejob.cpp
    lib/sources/flatpak/unit.cpp
    lib/sources/source.cpp
    lib/sources/sources.cpp)
set_target_properties(zum-core PROPERTIES AUTOMOC ON)
target_link_libraries(zum-core PUBLIC Qt6::Core KF6::CoreAddons PRIVATE Qt6::Concurrent KF6::I18n)

# The command line but its main(), for its tests too.
add_library(zum-cli STATIC
    cli/commands/info.cpp
    cli/commands/install.cpp
    cli/commands/search.cpp
    cli/commands/uninstall.cpp
    cli/commands/update.cpp
    cli/commands/source/disable.cpp
    cli/commands/source/enable.cpp
    cli/commands/source/install.cpp
    cli/commands/source/source.cpp
    cli/commands/source/uninstall.cpp
    cli/core/arguments.cpp
    cli/core/jobrunner.cpp
    cli/core/lock.cpp
    cli/core/privileges.cpp
    cli/core/sources.cpp
    cli/output/installjson.cpp
    cli/output/packageinfoformat.cpp
    cli/output/packagetable.cpp
    cli/output/progress.cpp
    cli/output/terminal.cpp)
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
# Who installs with zum-desktop (pkexec): only wheel, with their own password.
install(FILES polkit/zum.rules DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/rules.d RENAME 50-brescaos-zum.rules)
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
        desktop/dialogs/aboutdialog.cpp
        desktop/dialogs/aboutdialog.h
        desktop/models/featuredmodel.cpp
        desktop/models/featuredmodel.h
        desktop/models/installedmodel.cpp
        desktop/models/installedmodel.h
        desktop/models/installtasksmodel.cpp
        desktop/models/installtasksmodel.h
        desktop/models/taskpackage.h
        desktop/models/taskqueue.cpp
        desktop/models/taskqueue.h
        desktop/models/packagedetails.cpp
        desktop/models/packagedetails.h
        desktop/models/sourceinfo.cpp
        desktop/models/sourceinfo.h
    QML_FILES
        desktop/qml/Main.qml
        desktop/qml/pages/ContentPage.qml
        desktop/qml/pages/ExplorePage.qml
        desktop/qml/pages/InstalledPage.qml
        desktop/qml/pages/UpdatesPage.qml
        desktop/qml/pages/CategoryPage.qml
        desktop/qml/pages/PackagePage.qml
        desktop/qml/pages/AppPage.qml
        desktop/qml/pages/ToolPage.qml
        desktop/qml/components/PackageCard.qml
        desktop/qml/components/InstalledRow.qml
        desktop/qml/components/TaskRow.qml
        desktop/qml/components/TaskProgress.qml
        desktop/qml/components/PackageIcon.qml
        desktop/qml/components/Badge.qml
        desktop/qml/components/PackageActions.qml
        desktop/qml/components/Screenshots.qml
        desktop/qml/components/Skeleton.qml
        desktop/qml/components/Permissions.qml
    RESOURCES
        desktop/qml/images/tool-mark.svg
)
# The QML type registration Qt generates includes its headers by their names.
target_include_directories(zum-desktop-ui PRIVATE desktop/dialogs desktop/models)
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
