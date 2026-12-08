# image/build/compile_translations.sh writes it: kcm_brescaos_autotile.json.in
# with its translations.
set(TRANSLATED_METADATA_DIR "" CACHE PATH "Folder with the translated kcm_brescaos_autotile.json")
set(metadata "${TRANSLATED_METADATA_DIR}/kcm_brescaos_autotile.json")
if(NOT EXISTS "${metadata}")
    message(FATAL_ERROR "TRANSLATED_METADATA_DIR has no kcm_brescaos_autotile.json")
endif()

# <Qt plugins>/plasma/kcms/systemsettings/kcm_brescaos_autotile.so, with ui/
# (next to this file: kcmutils_add_qml_kcm takes it from there) compiled in.
# Its translation domain is its plugin id.
kcmutils_add_qml_kcm(kcm_brescaos_autotile SOURCES kcm.cpp DISABLE_DESKTOP_FILE_GENERATION)
# moc finds kcm.cpp's kcm_brescaos_autotile.json in the include folders.
target_include_directories(kcm_brescaos_autotile PRIVATE "${TRANSLATED_METADATA_DIR}")
target_link_libraries(kcm_brescaos_autotile PRIVATE KF6::KCMUtilsQuick)

# Its .desktop, which lets the launcher's search find it, from the translated
# metadata, as in updates-kcm.
set(desktop_file "${CMAKE_CURRENT_BINARY_DIR}/kcm_brescaos_autotile.desktop")
add_custom_command(OUTPUT "${desktop_file}"
    COMMAND KF6::kcmdesktopfilegenerator "${metadata}" "${desktop_file}"
    DEPENDS "${metadata}")
add_custom_target(kcm_brescaos_autotile-desktop ALL DEPENDS "${desktop_file}")
install(FILES "${desktop_file}" DESTINATION ${KDE_INSTALL_APPDIR})
