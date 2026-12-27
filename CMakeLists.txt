cmake_minimum_required(VERSION 3.22)
project(spacedock VERSION 0.7.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.6 REQUIRED COMPONENTS Core Gui Qml Quick DBus Widgets Concurrent)
find_package(KF6Config 6.0 REQUIRED)
find_package(KF6CoreAddons 6.0 REQUIRED)
find_package(KF6Service 6.0 REQUIRED)
find_package(KF6WidgetsAddons 6.0 REQUIRED)
qt_standard_project_setup()
qt_add_executable(spacedock src/loginsettings.h src/singleinstance.h src/folderservices.cpp src/folderservices.h src/trashcontroller.cpp src/trashcontroller.h src/imagepicker.cpp src/imagepicker.h src/docklifecycle.cpp src/docklifecycle.h src/main.cpp src/dockbackend.cpp src/dockbackend.h src/appimagestore.cpp src/appimagestore.h src/appimagecontroller.cpp src/appimagecontroller.h src/tooltipshadow.cpp src/tooltipshadow.h src/tuning.cpp src/tuning.h src/submenuplacement.h src/magnification.cpp src/magnification.h src/docklayout.cpp src/docklayout.h)
target_link_libraries(spacedock PRIVATE Qt6::Quick Qt6::DBus Qt6::Widgets Qt6::Concurrent KF6::ConfigCore KF6::CoreAddons KF6::Service KF6::WidgetsAddons)
set(DOCK_UI_RESOURCES
    qml/Main.qml qml/DockSettings.qml qml/ApplicationSettings.qml
    qml/AutoHideController.qml qml/TouchController.qml qml/ExternalDropController.qml qml/DragController.qml
    qml/AppImageSetupMenu.qml qml/TaskArtwork.qml qml/AppImageArtworkTransition.qml
    qml/TaskMenu.qml qml/TaskDelegate.qml qml/FolderView.qml qml/TrashItem.qml qml/DockMenu.qml qml/DockMenuItem.qml
    qml/DockMenuSeparator.qml qml/DockToolTip.qml qml/Bounce.qml qml/Magnification.js
    qml/Shelf.qml qml/RunningLight.qml qml/DockWindow.qml qml/PreviewWindow.qml tuning.json)
set(DOCK_ARTWORK_RESOURCES
    assets/icons/appimage_closed.png assets/icons/appimage_open.png
    assets/icons/trash_empty.png assets/icons/trash_full.png)
qt_add_resources(spacedock ui PREFIX "/" FILES ${DOCK_UI_RESOURCES})
qt_add_resources(spacedock appimage_artwork PREFIX "/" FILES ${DOCK_ARTWORK_RESOURCES})
# Translation catalogs are optional; a source-only build needs no Linguist tools.
file(GLOB DOCK_TRANSLATIONS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/translations/spacedock_*.ts")
if(DOCK_TRANSLATIONS)
    find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
    qt_add_lrelease(spacedock TS_FILES ${DOCK_TRANSLATIONS} OPTIONS -nounfinished
        QM_FILES_OUTPUT_VARIABLE DOCK_QM_FILES)
    foreach(qm IN LISTS DOCK_QM_FILES)
        get_filename_component(qm_name "${qm}" NAME)
        set_source_files_properties("${qm}" PROPERTIES QT_RESOURCE_ALIAS "${qm_name}")
    endforeach()
    qt_add_resources(spacedock translations PREFIX "/translations" FILES ${DOCK_QM_FILES})
endif()
include(CTest)
# Development helper: a real, independently launched Wayland app with a delayed
# first window. It is intentionally not part of the installed dock package.
if(BUILD_TESTING)
qt_add_executable(spacedock-launch-test src/launchtest.cpp)
target_link_libraries(spacedock-launch-test PRIVATE Qt6::Quick)
qt_add_resources(spacedock-launch-test launchtestui PREFIX "/" FILES qml/LaunchTestWindow.qml)
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/spacedock-launch-test.desktop" CONTENT
"[Desktop Entry]
Type=Application
Name=Slow Launch Test (3 seconds)
Comment=Wait three seconds before showing a ready window
Exec=\"$<TARGET_FILE:spacedock-launch-test>\"
Icon=system-run
Terminal=false
StartupNotify=true
Categories=Development;
" FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ WORLD_READ)
add_dependencies(spacedock spacedock-launch-test)
endif()
# The development registration must identify the actual build executable, not
# an installed path or shell wrapper: KWin matches the canonical Exec path.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/data/spacedock.desktop.in" DOCK_DESKTOP_TEMPLATE)
string(REPLACE "@SPACEDOCK_EXEC@" "$<TARGET_FILE:spacedock>" DOCK_DESKTOP_BUILD "${DOCK_DESKTOP_TEMPLATE}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/spacedock.desktop" CONTENT "${DOCK_DESKTOP_BUILD}")
include(GNUInstallDirs)
configure_file(cmake/InstallDesktop.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/InstallDesktop.cmake @ONLY)
install(SCRIPT ${CMAKE_CURRENT_BINARY_DIR}/InstallDesktop.cmake)
install(TARGETS spacedock RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
configure_file(tools/uninstall.py ${CMAKE_CURRENT_BINARY_DIR}/spacedock-uninstall @ONLY)
install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/spacedock-uninstall DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES tuning.json DESTINATION ${CMAKE_INSTALL_DATADIR}/spacedock)
install(FILES assets/MANIFEST.csv DESTINATION ${CMAKE_INSTALL_DATADIR}/spacedock/assets)
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(installation-test tests/installation_test.cpp src/loginsettings.h src/singleinstance.h)
    target_include_directories(installation-test PRIVATE src)
    target_link_libraries(installation-test PRIVATE Qt6::Test)
    add_test(NAME installation COMMAND installation-test)
    add_test(NAME install-update-remove COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_installation.py ${CMAKE_CURRENT_BINARY_DIR})
    add_test(NAME uninstall COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_uninstall.py ${CMAKE_SOURCE_DIR}/tools/uninstall.py)
    find_package(Qt6 QUIET COMPONENTS LinguistTools)
    if(TARGET Qt6::lrelease)
        qt_add_executable(translation-test tests/translation_test.cpp src/translations.h)
        qt_add_lrelease(translation-test TS_FILES tests/translation_fixture.ts
            QM_FILES_OUTPUT_VARIABLE translation_fixture_qm)
        set_source_files_properties(${translation_fixture_qm} PROPERTIES QT_RESOURCE_ALIAS "spacedock_fr_FR.qm")
        target_include_directories(translation-test PRIVATE src)
        target_link_libraries(translation-test PRIVATE Qt6::Test Qt6::Qml)
        qt_add_resources(translation-test translation_fixture PREFIX "/translations" FILES ${translation_fixture_qm})
        qt_add_resources(translation-test production_translations PREFIX "/translations" FILES ${DOCK_QM_FILES})
        add_test(NAME translation COMMAND translation-test)
    endif()
    qt_add_executable(tuning-test tests/tuning_test.cpp src/tuning.cpp src/tuning.h)
    target_include_directories(tuning-test PRIVATE src)
    target_link_libraries(tuning-test PRIVATE Qt6::Test)
    qt_add_resources(tuning-test defaults PREFIX "/" FILES tuning.json)
    add_test(NAME tuning COMMAND tuning-test)
    add_executable(launcher-trust-test tests/launcher_trust_test.cpp)
    target_link_libraries(launcher-trust-test PRIVATE Qt6::Core KF6::ConfigCore)
    add_test(NAME launcher-trust COMMAND launcher-trust-test ${CMAKE_CURRENT_BINARY_DIR}/spacedock-launch-test.desktop)
    add_test(NAME desktop-registration COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_desktop_registration.py ${CMAKE_SOURCE_DIR}/tools/register_desktop.py ${CMAKE_CURRENT_BINARY_DIR})
    set_tests_properties(desktop-registration PROPERTIES TIMEOUT 45)
    add_test(NAME slow-launch-app COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_launch_app.py $<TARGET_FILE:spacedock-launch-test> ${CMAKE_CURRENT_BINARY_DIR}/spacedock-launch-test.desktop)
    set_tests_properties(slow-launch-app PROPERTIES TIMEOUT 15 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    qt_add_executable(startupenvironment-test tests/startupenvironment_test.cpp)
    target_include_directories(startupenvironment-test PRIVATE src)
    target_link_libraries(startupenvironment-test PRIVATE Qt6::Test)
    add_test(NAME launch-environment COMMAND startupenvironment-test)
    qt_add_executable(magnification-test tests/magnification_test.cpp src/magnification.cpp src/magnification.h src/docklayout.cpp src/docklayout.h)
    target_include_directories(magnification-test PRIVATE src)
    target_link_libraries(magnification-test PRIVATE Qt6::Test Qt6::Qml)
    qt_add_resources(magnification-test geometry PREFIX "/" FILES qml/Magnification.js)
    add_test(NAME magnification COMMAND magnification-test)
    qt_add_executable(appimagestore-test tests/appimagestore_test.cpp src/appimagestore.cpp src/appimagestore.h)
    target_include_directories(appimagestore-test PRIVATE src)
    target_link_libraries(appimagestore-test PRIVATE Qt6::Test Qt6::Gui KF6::ConfigCore KF6::CoreAddons KF6::Service)
    add_test(NAME appimage-store COMMAND appimagestore-test)
    set_tests_properties(appimage-store PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    # Compile the shared backend once; keep suite fixtures local to their owner.
    add_library(dock-ui-test-support STATIC
        tests/launcher_model.h
        src/folderservices.cpp src/folderservices.h
        src/trashcontroller.cpp src/trashcontroller.h
        src/imagepicker.cpp src/imagepicker.h
        src/dockbackend.cpp src/dockbackend.h
        src/appimagestore.cpp src/appimagestore.h
        src/appimagecontroller.cpp src/appimagecontroller.h
        src/tooltipshadow.cpp src/tooltipshadow.h src/tuning.cpp src/tuning.h)
    target_include_directories(dock-ui-test-support PUBLIC src tests)
    target_link_libraries(dock-ui-test-support PUBLIC Qt6::Test Qt6::Quick Qt6::DBus Qt6::Widgets Qt6::Concurrent KF6::ConfigCore KF6::CoreAddons KF6::Service KF6::WidgetsAddons)
    function(add_dock_ui_test target source test_name)
        # Linked into each executable, not the static library, so the
        # startup function that registers DockLayout for QML is never dropped.
        qt_add_executable(${target} ${source} src/magnification.cpp src/docklayout.cpp)
        set_target_properties(${target} PROPERTIES AUTOUIC OFF)
        target_link_libraries(${target} PRIVATE dock-ui-test-support)
        qt_add_resources(${target} ${target}_ui PREFIX "/" FILES ${DOCK_UI_RESOURCES})
        qt_add_resources(${target} ${target}_artwork PREFIX "/" FILES ${DOCK_ARTWORK_RESOURCES})
        add_test(NAME ${test_name} COMMAND ${target})
        set_tests_properties(${test_name} PROPERTIES TIMEOUT 45 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
    endfunction()
    add_dock_ui_test(magnification-ui-test tests/magnification_ui_test.cpp magnification-ui)
    # This suite exercises several real-time animations and can exceed the
    # shared 45-second limit even when every assertion succeeds.
    set_tests_properties(magnification-ui PROPERTIES TIMEOUT 120)
    add_dock_ui_test(appimage-integration-test tests/appimage_integration_test.cpp appimage-integration)
    add_dock_ui_test(touch-ui-test tests/touch_ui_test.cpp touch-ui)
    add_dock_ui_test(artwork-ui-test tests/artwork_ui_test.cpp artwork-ui)
    add_dock_ui_test(dockbackend-test tests/dockbackend_test.cpp dock-backend)
    add_test(NAME asset-policy COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_assets.py --root ${CMAKE_SOURCE_DIR})
    add_test(NAME asset-policy-tests COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_asset_policy.py)
    add_test(NAME dock-lifecycle COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_dock_lifecycle.py $<TARGET_FILE:spacedock> ${CMAKE_SOURCE_DIR}/tuning.json)
    set_tests_properties(dock-lifecycle PROPERTIES TIMEOUT 30)
    add_test(NAME qml-smoke COMMAND spacedock --smoke-test)
    set_tests_properties(qml-smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
endif()
