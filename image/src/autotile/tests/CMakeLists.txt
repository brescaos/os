find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)
# A session bus of their own (dbus-daemon) for the tests that need one.
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)

# Where ecm_add_qml_module puts com.brescaos.autotile in the build.
set(qml_import_dir "${CMAKE_BINARY_DIR}/bin")

# Autotiling's state, on a temporary kwinrc, and its calls to a fake KWin.
add_executable(autotilelayouttest common/autotilelayouttest.cpp)
target_link_libraries(autotilelayouttest PRIVATE autotile-core Qt6::Test)
add_test(NAME autotilelayouttest COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:autotilelayouttest>)

# The KCM as System Settings loads it, and its page.
add_executable(kcmtest kcm/kcmtest.cpp)
target_link_libraries(kcmtest PRIVATE KF6::KCMUtilsQuick KF6::ConfigCore Qt6::Quick Qt6::Test)
target_compile_definitions(kcmtest PRIVATE
    KCM_PLUGIN_FILE="$<TARGET_FILE:kcm_brescaos_autotile>"
    QML_IMPORT_DIR="${qml_import_dir}")
add_dependencies(kcmtest kcm_brescaos_autotile autotile-qml)
add_test(NAME kcmtest COMMAND kcmtest)

# The layouts' list and symbols (Qt Quick Test, qml/tst_*.qml).
add_executable(qmltest qml/qmltest.cpp)
target_link_libraries(qmltest PRIVATE Qt6::Qml Qt6::QuickTest)
target_compile_definitions(qmltest PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
    QML_IMPORT_DIR="${qml_import_dir}")
add_dependencies(qmltest autotile-qml)
add_test(NAME qmltest COMMAND qmltest)

# The script, as src/CMakeLists.txt puts it together, in Qt's JavaScript
# engine, KWin's own, with a stub of KWin's API (Qt Quick Test,
# script/tst_*.qml).
add_executable(scripttest script/scripttest.cpp)
target_link_libraries(scripttest PRIVATE autotile-core Qt6::Qml Qt6::QuickTest)
target_compile_definitions(scripttest PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/script"
    SCRIPT_FILE="${CMAKE_BINARY_DIR}/src/main.js")
add_dependencies(scripttest script)
add_test(NAME scripttest COMMAND scripttest)

# No display needed, and English whatever the developer's locale. Only
# autotilelayouttest has a session bus (dbus-run-session gives it one).
set_tests_properties(autotilelayouttest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LANGUAGE=en")
set_tests_properties(kcmtest qmltest scripttest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;DBUS_SESSION_BUS_ADDRESS=disabled:;LANGUAGE=en")

# They all read and write the one test-mode kwinrc, so not at the same time.
set_tests_properties(autotilelayouttest kcmtest qmltest scripttest PROPERTIES RESOURCE_LOCK kwinrc)
