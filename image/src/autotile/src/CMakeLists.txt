# The script: KWin loads one file and scripts can't include others, so the
# layouts and then main.js, into main.js here (tests/CMakeLists.txt runs it).
# Its metadata.json comes with the translations.
file(GLOB layouts CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/script/layouts/*.js)
list(SORT layouts)
set(script_sources ${layouts} ${CMAKE_CURRENT_SOURCE_DIR}/script/main.js)
set(script ${CMAKE_CURRENT_BINARY_DIR}/main.js)
add_custom_command(OUTPUT ${script}
    COMMAND ${CMAKE_COMMAND} -E cat ${script_sources} > ${script}
    DEPENDS ${script_sources})
add_custom_target(script ALL DEPENDS ${script})
install(FILES ${script} DESTINATION ${KDE_INSTALL_DATADIR}/kwin/scripts/com.brescaos.autotile/contents/code)

# Autotiling's state (AutotileLayout), a static library for the tests, with its
# metatypes, so the QML module's qmltypes describe it (QML_FOREIGN).
add_library(autotile-core STATIC common/autotilelayout.cpp)
target_include_directories(autotile-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_compile_definitions(autotile-core PRIVATE TRANSLATION_DOMAIN="kcm_brescaos_autotile")
target_link_libraries(autotile-core PUBLIC Qt6::Core Qt6::DBus KF6::ConfigCore KF6::CoreAddons KF6::I18n)
qt_extract_metatypes(autotile-core)

# The QML module com.brescaos.autotile, for the applet and the KCM: the state,
# and the layouts' list and symbols (qml/).
ecm_add_qml_module(autotile-qml URI com.brescaos.autotile GENERATE_PLUGIN_SOURCE)
target_sources(autotile-qml PRIVATE common/autotilelayoutqml.h)
ecm_target_qml_sources(autotile-qml SOURCES qml/LayoutList.qml qml/LayoutIcon.qml)
# Next to the compiled QML, which finds them relative to itself.
qt_add_resources(autotile-qml "autotile-icons"
    PREFIX "/qt/qml/com/brescaos/autotile/icons"
    BASE qml/icons
    FILES qml/icons/layout-binary-tree-symbolic.svg qml/icons/layout-master-symbolic.svg
        qml/icons/layout-grid-symbolic.svg qml/icons/layout-none-symbolic.svg)
target_link_libraries(autotile-qml PRIVATE autotile-core Qt6::Qml Qt6::Quick)
ecm_finalize_qml_module(autotile-qml DESTINATION ${KDE_INSTALL_QMLDIR})

add_subdirectory(kcm)
