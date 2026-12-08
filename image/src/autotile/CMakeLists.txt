# Autotiling (README.md): the KWin script (src/script/), its KCM (src/kcm/)
# and the QML module that and the tray applet share (com.brescaos.autotile:
# src/common/, src/qml/). The applet (src/applet/) and the translations
# aren't compiled: image/Containerfile copies them. Built by its
# autotile-build stage, by the development VM's hot reload and, with its
# tests, by make check-autotile.
cmake_minimum_required(VERSION 3.22)

project(autotile LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# autotile-core goes into the QML module and the tests, shared objects.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# The tests only with -DBUILD_TESTING=ON (scripts/check_autotile.sh): the image
# and the hot reload don't build them.
set(BUILD_TESTING OFF CACHE BOOL "Build the tests")

find_package(ECM 6.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(ECMQmlModule)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core DBus Qml Quick)
find_package(KF6 6.0 REQUIRED COMPONENTS Config CoreAddons I18n KCMUtils)

# make check-autotile measures how much of the C++ its tests run (gcov), and
# only it builds them.
if(BUILD_TESTING)
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
