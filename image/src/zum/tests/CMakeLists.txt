find_package(Qt6 REQUIRED COMPONENTS Test)
include(ECMAddTests)
set(CMAKE_AUTOMOC ON)

# The library's tests, each at its source's path.
# How a program runs, with the fakes of systemd-run and systemctl.
ecm_add_test(lib/core/commandtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME commandtest)
target_compile_definitions(commandtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Who ran zum as root: sudo's or pkexec's user.
ecm_add_test(lib/core/invokingusertest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME invokingusertest)
ecm_add_test(lib/sources/brew/sandboxtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME sandboxtest)
# What root checks before touching anything of Homebrew's.
ecm_add_test(lib/sources/brew/checkstest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME checkstest)
set_tests_properties(checkstest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# Installing Homebrew with fakes of every program it runs.
ecm_add_test(lib/sources/brew/jobs/installjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME installtest)
target_compile_definitions(installtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Its analytics, with the same fakes.
ecm_add_test(lib/sources/brew/jobs/analyticsjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME analyticstest)
target_compile_definitions(analyticstest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Removing it, with the same fakes.
ecm_add_test(lib/sources/brew/jobs/uninstalljobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME uninstalltest)
target_compile_definitions(uninstalltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Updating its catalog, with the same fakes.
ecm_add_test(lib/sources/brew/jobs/updatejobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME brewupdatetest)
target_compile_definitions(brewupdatetest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Searching it, with a fake of its shim.
ecm_add_test(lib/sources/brew/jobs/searchjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME brewsearchtest)
target_compile_definitions(brewsearchtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Installing a formula, with the fakes of every program.
ecm_add_test(lib/sources/brew/jobs/installformulajobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME installformulatest)
target_compile_definitions(installformulatest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Removing a formula, with the fakes of every program.
ecm_add_test(lib/sources/brew/jobs/uninstallformulajobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME uninstallformulatest)
target_compile_definitions(uninstallformulatest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Listing what it has installed, with a fake of its shim.
ecm_add_test(lib/sources/brew/jobs/listinstalledjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME brewlistinstalledtest)
target_compile_definitions(brewlistinstalledtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Finding out about a formula, with the same fake.
ecm_add_test(lib/sources/brew/jobs/infojobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME brewinfotest)
target_compile_definitions(brewinfotest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Each source's featured packages: zum's list and one of the test's.
ecm_add_test(lib/packages/featuredlisttest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME featuredtest)
target_compile_definitions(featuredtest PRIVATE CONFIG_DIR="${CMAKE_SOURCE_DIR}/config")
# Finding the featured formulae, with a fake of its shim.
ecm_add_test(lib/sources/brew/jobs/listfeaturedjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME brewlistfeaturedtest)
target_compile_definitions(brewlistfeaturedtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Finding the featured apps, in a catalog of the test's and with a fake of flatpak.
ecm_add_test(lib/sources/flatpak/jobs/listfeaturedjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpaklistfeaturedtest)
target_compile_definitions(flatpaklistfeaturedtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Which sources are enabled, in settings of the test's.
ecm_add_test(lib/core/settingstest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME settingstest)
# Every source, and the jobs each makes.
ecm_add_test(lib/sources/sourcestest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME sourcestest)
# How packages rank and which are called a name, whatever their source.
ecm_add_test(lib/packages/rankingtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME searchtest)
# Updating Flatpak's catalog, with fakes of systemd-run and flatpak.
ecm_add_test(lib/sources/flatpak/jobs/updatejobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpakupdatetest)
target_compile_definitions(flatpakupdatetest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Searching it, with a fake of flatpak.
ecm_add_test(lib/sources/flatpak/jobs/searchjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpaksearchtest)
target_compile_definitions(flatpaksearchtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Installing an app, with fakes of systemd-run and flatpak.
ecm_add_test(lib/sources/flatpak/jobs/installjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpakinstalltest)
target_compile_definitions(flatpakinstalltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Removing an app, with the same fakes.
ecm_add_test(lib/sources/flatpak/jobs/uninstalljobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpakuninstalltest)
target_compile_definitions(flatpakuninstalltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Listing what it has installed, with a fake of flatpak.
ecm_add_test(lib/sources/flatpak/jobs/listinstalledjobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpaklistinstalledtest)
target_compile_definitions(flatpaklistinstalledtest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
# Finding out about an app, with the same fake.
ecm_add_test(lib/sources/flatpak/jobs/infojobtest.cpp LINK_LIBRARIES zum-core Qt6::Test TEST_NAME flatpakinfotest)
target_compile_definitions(flatpakinfotest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")

# The command line's parts.
ecm_add_test(cli/output/terminaltest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME terminaltest)
ecm_add_test(cli/core/locktest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME locktest)
set_tests_properties(locktest PROPERTIES ENVIRONMENT "LANGUAGE=en")
ecm_add_test(cli/core/argumentstest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME argumentstest)
set_tests_properties(argumentstest PROPERTIES ENVIRONMENT "LANGUAGE=en")
ecm_add_test(cli/core/jobrunnertest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME jobrunnertest)
ecm_add_test(cli/commands/infotest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME infotest)
set_tests_properties(infotest PROPERTIES ENVIRONMENT "LANGUAGE=en")
ecm_add_test(cli/output/progresstest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME progresstest)
set_tests_properties(progresstest PROPERTIES ENVIRONMENT "LANGUAGE=en")
ecm_add_test(cli/output/installjsontest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME installjsontest)
ecm_add_test(cli/output/packagetabletest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME clisearchtest)
ecm_add_test(cli/output/packageinfoformattest.cpp LINK_LIBRARIES zum-cli Qt6::Test TEST_NAME cliinfotest)

# zum's command line, run as a user would, in English whatever the
# developer's locale.

# Adds the test name: zum with the arguments after ARGUMENTS passes if what
# it prints (stdout and stderr) matches the regular expression OUTPUT and it
# exits with 0, or with 1 if FAILS.
function(add_zum_test name)
    cmake_parse_arguments(PARSE_ARGV 1 test "FAILS" "OUTPUT" "ARGUMENTS")
    add_test(NAME ${name} COMMAND zum ${test_ARGUMENTS})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "LANGUAGE=en" PASS_REGULAR_EXPRESSION "${test_OUTPUT}")
    # PASS_REGULAR_EXPRESSION ignores the exit status: a second test checks it.
    add_test(NAME ${name}-status COMMAND zum ${test_ARGUMENTS})
    set_tests_properties(${name}-status PROPERTIES WILL_FAIL ${test_FAILS})
endfunction()

string(REPLACE "." "\\." escaped_version "${ZUM_VERSION}")
add_zum_test(version ARGUMENTS --version OUTPUT "^zum ${escaped_version}\n$")

# Every level has its own help, with its usage first.
add_zum_test(help ARGUMENTS --help
    OUTPUT "^Usage: zum \\[options\\] <command>\nBrescaOS's software manager\\.\n.*info.*install.*search.*source.*uninstall.*update")
add_zum_test(uninstall-help ARGUMENTS uninstall --help
    OUTPUT "^Usage: zum uninstall \\[options\\] <name>\nRemoves an installed package, found by its id or its name.*--brew.*--flatpak.*--yes.*--format.*name")
add_zum_test(install-help ARGUMENTS install --help
    OUTPUT "^Usage: zum install \\[options\\] <name>\nInstalls a package, found as zum info finds it, with its source\\..*--brew.*--flatpak.*--yes.*--format.*name")
add_zum_test(info-help ARGUMENTS info --help
    OUTPUT "^Usage: zum info \\[options\\] <id>\nShows what a package is, found by its id or its name.*--brew.*--flatpak.*id")
add_zum_test(search-help ARGUMENTS search --help
    OUTPUT "^Usage: zum search \\[options\\] <name>\nSearches the catalogs of the sources of software, at once: .*name")
add_zum_test(update-help ARGUMENTS update --help
    OUTPUT "^Usage: zum update \\[options\\]\nUpdates the catalogs of the sources of software, at once\\..*--brew.*--flatpak")
add_zum_test(source-help ARGUMENTS source --help
    OUTPUT "^Usage: zum source \\[options\\] <command>\nManages the sources of software\\.\n.*install.*uninstall.*enable.*disable")
add_zum_test(source-enable-help ARGUMENTS source enable --help
    OUTPUT "^Usage: zum source enable \\[options\\] <source>\nEnables a source of software.*brew.*flatpak")
add_zum_test(source-disable-help ARGUMENTS source disable --help
    OUTPUT "^Usage: zum source disable \\[options\\] <source>\nDisables a source of software.*brew.*flatpak")
add_zum_test(source-enable-no-source FAILS ARGUMENTS source enable OUTPUT "^zum: missing source\\. Sources: brew, flatpak\n$")
add_zum_test(source-disable-unknown-source FAILS ARGUMENTS source disable nonexistent
    OUTPUT "^zum: unknown source: nonexistent\\. Sources: brew, flatpak\n$")
add_zum_test(source-uninstall-help ARGUMENTS source uninstall --help
    OUTPUT "^Usage: zum source uninstall \\[options\\] <source>\nRemoves a source of software and everything installed from it, for every user\\.\n.*--yes.*brew")
add_zum_test(source-install-help ARGUMENTS source install --help
    OUTPUT "^Usage: zum source install \\[options\\] <source>\nInstalls a source of software and enables it\\.\n.*brew")

# What's missing or unknown fails, saying what there is.
add_zum_test(no-command FAILS OUTPUT "^zum: missing command: run 'zum --help' to see them\\.\n$")
add_zum_test(unknown-command FAILS ARGUMENTS nonexistent
    OUTPUT "^zum: unknown command: nonexistent\\. Commands: info, install, search, source, uninstall, update\n$")
add_zum_test(unknown-option FAILS ARGUMENTS --nonexistent OUTPUT "^zum: Unknown option 'nonexistent'\\.\n$")
add_zum_test(source-no-command FAILS ARGUMENTS source
    OUTPUT "^zum: missing command: run 'zum source --help' to see them\\.\n$")
add_zum_test(source-unknown-command FAILS ARGUMENTS source nonexistent
    OUTPUT "^zum: unknown command: nonexistent\\. Commands: install, uninstall, enable, disable\n$")
add_zum_test(source-install-no-source FAILS ARGUMENTS source install OUTPUT "^zum: missing source\\. Sources: brew\n$")
add_zum_test(source-install-unknown-source FAILS ARGUMENTS source install nonexistent
    OUTPUT "^zum: unknown source: nonexistent\\. Sources: brew\n$")
add_zum_test(source-install-extra-argument FAILS ARGUMENTS source install brew extra
    OUTPUT "^zum: unexpected argument: extra\n$")
add_zum_test(search-no-name FAILS ARGUMENTS search OUTPUT "^zum: missing name: what to search for\\.\n$")
add_zum_test(search-unexpected-argument FAILS ARGUMENTS search node extra OUTPUT "^zum: unexpected argument: extra\n$")
add_zum_test(info-no-id FAILS ARGUMENTS info OUTPUT "^zum: missing id: what to show\\.\n$")
add_zum_test(info-unexpected-argument FAILS ARGUMENTS info node extra OUTPUT "^zum: unexpected argument: extra\n$")
add_zum_test(install-no-name FAILS ARGUMENTS install OUTPUT "^zum: missing name: what to install\\.\n$")
add_zum_test(install-unexpected-argument FAILS ARGUMENTS install node extra OUTPUT "^zum: unexpected argument: extra\n$")
add_zum_test(install-unknown-format FAILS ARGUMENTS install --format=xml node
    OUTPUT "^zum: unknown format: xml\\. Formats: json, text\n$")
add_zum_test(install-json-without-yes FAILS ARGUMENTS install --format=json node
    OUTPUT "^zum: --format=json needs --yes: it can't ask\\.\n$")
add_zum_test(uninstall-no-name FAILS ARGUMENTS uninstall OUTPUT "^zum: missing name: what to remove\\.\n$")
add_zum_test(uninstall-unexpected-argument FAILS ARGUMENTS uninstall node extra OUTPUT "^zum: unexpected argument: extra\n$")
add_zum_test(uninstall-unknown-format FAILS ARGUMENTS uninstall --format=xml node
    OUTPUT "^zum: unknown format: xml\\. Formats: json, text\n$")
add_zum_test(uninstall-json-without-yes FAILS ARGUMENTS uninstall --format=json node
    OUTPUT "^zum: --format=json needs --yes: it can't ask\\.\n$")
add_zum_test(update-unexpected-argument FAILS ARGUMENTS update brew OUTPUT "^zum: unexpected argument: brew\n$")
add_zum_test(update-unknown-option FAILS ARGUMENTS update --nonexistent OUTPUT "^zum: Unknown option 'nonexistent'\\.\n$")
add_zum_test(source-uninstall-unknown-source FAILS ARGUMENTS source uninstall nonexistent
    OUTPUT "^zum: unknown source: nonexistent\\. Sources: brew\n$")

# Installing, removing and updating need root; skipped when the tests run as
# root (the CI's container).
foreach(command "source install brew" "source uninstall brew" "update" "source enable flatpak" "source disable flatpak")
    string(REPLACE " " "-" name "${command}")
    add_test(NAME ${name}-not-root
        COMMAND sh -c "[ \"$(id -u)\" -ne 0 ] || exit 77; exec \"$0\" ${command}" $<TARGET_FILE:zum>)
    set_tests_properties(${name}-not-root PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^zum: run it with sudo: sudo zum ${command}\n$")
endforeach()

# Searching and showing a package refuse root; only when the tests run as
# root (the CI's container).
foreach(command search info)
    add_test(NAME ${command}-root COMMAND sh -c "[ \"$(id -u)\" -eq 0 ] || exit 77; exec \"$0\" ${command} node" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-root PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^zum: zum ${command} doesn't need sudo: run it as your user\\.\n$")
endforeach()

# Installing and removing look as the user who ran sudo: root alone is
# refused; only when the tests run as root (the CI's container), without sudo.
foreach(command install uninstall)
    add_test(NAME ${command}-root COMMAND sh -c "[ \"$(id -u)\" -eq 0 ] || exit 77; exec env -u SUDO_UID \"$0\" ${command} node" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-root PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^zum: run it as your user, with or without sudo\\.\n$")
endforeach()

# With --format=json, what fails before the job is also a JSON line, alone
# on stdout; stderr and the exit status stay as without it. As a user:
# Homebrew, never installed where the tests run; as root (the CI's
# container): root alone, refused first.
set(brew_not_installed "Homebrew isn't installed\\. An administrator can install it with: sudo zum source install brew")
foreach(command install uninstall)
    set(run_as_user "[ \"$(id -u)\" -ne 0 ] || exit 77; exec \"$0\" ${command} --yes --format=json --brew node")
    add_test(NAME ${command}-json-error COMMAND sh -c "${run_as_user} 2>/dev/null" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-json-error PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^{\"error\":\"${brew_not_installed}\"}\n$")
    add_test(NAME ${command}-json-error-stderr COMMAND sh -c "${run_as_user} >/dev/null" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-json-error-stderr PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^zum: ${brew_not_installed}\n$")
    add_test(NAME ${command}-json-error-status COMMAND sh -c "${run_as_user}" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-json-error-status PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        WILL_FAIL TRUE)
    add_test(NAME ${command}-json-error-root
        COMMAND sh -c "[ \"$(id -u)\" -eq 0 ] || exit 77; exec env -u SUDO_UID -u PKEXEC_UID \"$0\" ${command} --yes --format=json node 2>/dev/null" $<TARGET_FILE:zum>)
    set_tests_properties(${command}-json-error-root PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
        PASS_REGULAR_EXPRESSION "^{\"error\":\"run it as your user, with or without sudo\\.\"}\n$")
endforeach()

# zum-desktop: its window, loaded and driven (Qt Quick Test, desktop/qml/tst_*.qml).
find_package(Qt6 REQUIRED COMPONENTS QuickTest)
add_executable(desktopqmltest desktop/qmltest.cpp)
set_target_properties(desktopqmltest PROPERTIES AUTOMOC ON)
target_link_libraries(desktopqmltest PRIVATE zum-desktop-ui zum-desktop-uiplugin Qt6::QuickTest)
target_compile_definitions(desktopqmltest PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/desktop/qml")
add_test(NAME desktopqmltest COMMAND desktopqmltest)
# No display or session bus needed, and English whatever the developer's locale.
set_tests_properties(desktopqmltest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DBUS_SESSION_BUS_ADDRESS=disabled:;LANGUAGE=en")

# Its Explore page's model, with a fake job and a fake pkexec.
ecm_add_test(desktop/models/featuredmodeltest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME featuredmodeltest)
target_compile_definitions(featuredmodeltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
set_tests_properties(featuredmodeltest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# Its Installed page's model, with fake jobs and a fake pkexec.
ecm_add_test(desktop/models/installedmodeltest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME installedmodeltest)
target_compile_definitions(installedmodeltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
set_tests_properties(installedmodeltest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# A package's page's details, with a fake job and a fake pkexec.
ecm_add_test(desktop/models/packagedetailstest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME packagedetailstest)
target_compile_definitions(packagedetailstest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
set_tests_properties(packagedetailstest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# Its installs and uninstalls, one at a time, with a fake pkexec.
ecm_add_test(desktop/models/taskqueuetest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME taskqueuetest)
target_compile_definitions(taskqueuetest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
set_tests_properties(taskqueuetest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# The Installed page's installs: a task queue's, with a fake pkexec, without its uninstalls.
ecm_add_test(desktop/models/installtasksmodeltest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME installtasksmodeltest)
target_compile_definitions(installtasksmodeltest PRIVATE FAKES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fakes")
set_tests_properties(installtasksmodeltest PROPERTIES ENVIRONMENT "LANGUAGE=en")
# What its QML knows of each source.
ecm_add_test(desktop/models/sourceinfotest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME sourceinfotest)
# Its Help > About Zum, offscreen.
ecm_add_test(desktop/dialogs/aboutdialogtest.cpp LINK_LIBRARIES zum-desktop-ui Qt6::Test TEST_NAME aboutdialogtest)
set_tests_properties(aboutdialogtest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DBUS_SESSION_BUS_ADDRESS=disabled:;LANGUAGE=en")

# zum-desktop refuses root; only when the tests run as root (the CI's container).
add_test(NAME desktop-root COMMAND sh -c "[ \"$(id -u)\" -eq 0 ] || exit 77; exec \"$0\"" $<TARGET_FILE:zum-desktop>)
set_tests_properties(desktop-root PROPERTIES ENVIRONMENT "LANGUAGE=en" SKIP_RETURN_CODE 77
    PASS_REGULAR_EXPRESSION "^zum-desktop: run it as your user, not as root\\.\n$")
