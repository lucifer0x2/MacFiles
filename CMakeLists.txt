cmake_minimum_required(VERSION 3.21)
project(Nautilus VERSION 0.1.0 LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Concurrent Gui Qml Quick Svg Test)
qt_standard_project_setup(REQUIRES 6.9)

# --- core: no UI, no platform headers ---------------------------------------
add_library(nautilus_core STATIC
    src/core/FileOperations.cpp src/core/FileOperations.h
    src/core/FileSystem.cpp src/core/FileSystem.h
    src/core/FolderModel.cpp src/core/FolderModel.h
    src/core/Places.cpp src/core/Places.h)
target_include_directories(nautilus_core PUBLIC src)
target_link_libraries(nautilus_core PUBLIC Qt6::Core Qt6::Concurrent)

# --- theme: theme files to tokens --------------------------------------------
add_library(nautilus_theme STATIC
    src/theme/ThemeColor.cpp src/theme/ThemeColor.h
    src/theme/ThemeData.h
    src/theme/ThemeLoader.cpp src/theme/ThemeLoader.h
    src/theme/ThemeManager.cpp src/theme/ThemeManager.h
    src/theme/ThemeTokens.cpp src/theme/ThemeTokens.h)
target_include_directories(nautilus_theme PUBLIC src)
target_link_libraries(nautilus_theme PUBLIC Qt6::Gui)
qt_add_resources(nautilus_theme "builtin_themes" PREFIX "/" FILES
    themes/adwaita-light.json
    themes/adwaita-dark.json)

# --- platform: the only AppKit user ------------------------------------------
add_library(nautilus_platform STATIC
    src/platform/macos/WindowChrome.mm src/platform/macos/WindowChrome.h)
target_include_directories(nautilus_platform PUBLIC src)
target_link_libraries(nautilus_platform PUBLIC Qt6::Gui "-framework AppKit")
set_source_files_properties(src/platform/macos/WindowChrome.mm PROPERTIES COMPILE_FLAGS "-fobjc-arc")

# --- app ------------------------------------------------------------------------
qt_add_executable(Nautilus MACOSX_BUNDLE
    src/main.cpp
    src/AppController.cpp src/AppController.h
    src/FileClipboard.cpp src/FileClipboard.h)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(Nautilus
    URI Nautilus
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/AppMenuBar.qml
        qml/Sidebar.qml
        qml/ContentHeader.qml
        qml/FileList.qml
        qml/FileRow.qml
        qml/FileActions.qml
        qml/NameDialog.qml
        qml/ConflictDialog.qml
        qml/SettingsWindow.qml
        qml/components/Icon.qml
        qml/components/HeaderButton.qml
        qml/components/SidebarRow.qml
        qml/components/ThemeCard.qml
        qml/components/TextButton.qml
        qml/components/DialogCard.qml
        qml/components/Toast.qml
        qml/components/StateLayer.qml)
qt_add_resources(Nautilus "icons" PREFIX "/icons" BASE assets/icons FILES
    assets/icons/nautilus-edit-find.svg
    assets/icons/go-previous-symbolic.svg
    assets/icons/go-next-symbolic.svg
    assets/icons/user-home-symbolic.svg
    assets/icons/user-desktop-symbolic.svg
    assets/icons/folder-documents-symbolic.svg
    assets/icons/folder-download-symbolic.svg
    assets/icons/folder-pictures-symbolic.svg
    assets/icons/folder.svg
    assets/icons/text-x-generic.svg)
target_link_libraries(Nautilus PRIVATE
    nautilus_core nautilus_theme nautilus_platform Qt6::Quick Qt6::Qml)
set_target_properties(Nautilus PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Nautilus"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.example.nautilus-macos"
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})

# --- tests ----------------------------------------------------------------------
enable_testing()
qt_add_executable(tst_theme tests/tst_theme.cpp)
target_link_libraries(tst_theme PRIVATE nautilus_theme Qt6::Test)
add_test(NAME tst_theme COMMAND tst_theme)

qt_add_executable(tst_fileops tests/tst_fileops.cpp)
target_link_libraries(tst_fileops PRIVATE nautilus_core Qt6::Test)
add_test(NAME tst_fileops COMMAND tst_fileops)
