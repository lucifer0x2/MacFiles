cmake_minimum_required(VERSION 3.21)
project(MacFiles VERSION 0.1.0 LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Concurrent Gui Qml Quick Svg Test Widgets)
qt_standard_project_setup(REQUIRES 6.9)

# --- core: no UI, no platform headers ---------------------------------------
qt_add_library(macfiles_core STATIC
    src/core/FileOperations.cpp src/core/FileOperations.h
    src/core/FileIcons.cpp src/core/FileIcons.h
    src/core/FileSystem.cpp src/core/FileSystem.h
    src/core/FolderEntry.cpp src/core/FolderEntry.h
    src/core/FolderModel.cpp src/core/FolderModel.h
    src/core/FolderSort.cpp src/core/FolderSort.h
    src/core/IconTheme.cpp src/core/IconTheme.h
    src/core/ItemProperties.cpp src/core/ItemProperties.h
    src/core/Location.cpp src/core/Location.h
    src/core/Packages.cpp src/core/Packages.h
    src/core/Places.cpp src/core/Places.h
    src/core/SearchEngine.cpp src/core/SearchEngine.h
    src/core/SearchMatcher.cpp src/core/SearchMatcher.h
    src/core/SearchQuery.h
    src/core/SearchText.cpp src/core/SearchText.h
    src/core/Volumes.cpp src/core/Volumes.h)
target_include_directories(macfiles_core PUBLIC src)
target_link_libraries(macfiles_core PUBLIC Qt6::Core Qt6::Concurrent)

# --- theme: theme files to tokens --------------------------------------------
qt_add_library(macfiles_theme STATIC
    src/theme/ThemeColor.cpp src/theme/ThemeColor.h
    src/theme/ThemeData.h
    src/theme/GnomeCss.cpp src/theme/GnomeCss.h
    src/theme/GnomeThemeImporter.cpp src/theme/GnomeThemeImporter.h
    src/theme/ThemeLoader.cpp src/theme/ThemeLoader.h
    src/theme/ThemeManager.cpp src/theme/ThemeManager.h
    src/theme/ThemeTokens.cpp src/theme/ThemeTokens.h
    src/theme/UiFont.cpp src/theme/UiFont.h)
target_include_directories(macfiles_theme PUBLIC src)
target_link_libraries(macfiles_theme PUBLIC Qt6::Gui)
qt_add_resources(macfiles_theme "builtin_themes" PREFIX "/" FILES
    themes/adwaita-light.json
    themes/adwaita-dark.json)
# Adwaita Sans, the UI font (assets/fonts/README.md).
qt_add_resources(macfiles_theme "fonts" PREFIX "/fonts" BASE assets/fonts FILES
    assets/fonts/AdwaitaSans-Regular.ttf)

# --- platform: the only AppKit user ------------------------------------------
qt_add_library(macfiles_platform STATIC
    src/platform/macos/WindowChrome.mm src/platform/macos/WindowChrome.h
    src/platform/macos/Workspace.mm src/platform/macos/Workspace.h
    src/platform/macos/Pointer.mm src/platform/macos/Pointer.h
    src/platform/macos/FileDrag.mm src/platform/macos/FileDrag.h
    src/platform/macos/SvgRender.mm src/platform/macos/SvgRender.h
    src/platform/macos/ImageInfo.mm src/platform/macos/ImageInfo.h
    src/platform/macos/Packages.mm src/platform/macos/Packages.h
    src/platform/macos/FullDiskAccess.mm src/platform/macos/FullDiskAccess.h
    src/platform/macos/OpenPanel.mm src/platform/macos/OpenPanel.h)
target_include_directories(macfiles_platform PUBLIC src)
target_link_libraries(macfiles_platform PUBLIC Qt6::Gui "-framework AppKit" "-framework ImageIO"
    "-framework UniformTypeIdentifiers")
set_source_files_properties(src/platform/macos/WindowChrome.mm src/platform/macos/Workspace.mm
    src/platform/macos/Pointer.mm src/platform/macos/FileDrag.mm
    src/platform/macos/SvgRender.mm src/platform/macos/ImageInfo.mm src/platform/macos/Packages.mm
    src/platform/macos/FullDiskAccess.mm src/platform/macos/OpenPanel.mm
    PROPERTIES COMPILE_OPTIONS -fobjc-arc)

# --- ui: QML module plus the objects it talks to; shared by the app and UI tests
qt_add_library(macfiles_ui STATIC
    src/AppController.cpp src/AppController.h
    src/Bookmarks.cpp src/Bookmarks.h
    src/Devices.cpp src/Devices.h
    src/DiskAccess.cpp src/DiskAccess.h
    src/TrashBin.cpp src/TrashBin.h
    src/DragImage.cpp src/DragImage.h
    src/FileClipboard.cpp src/FileClipboard.h
    src/IconProvider.cpp src/IconProvider.h
    src/IconThemes.cpp src/IconThemes.h
    src/ThemeImport.cpp src/ThemeImport.h
    src/QmlRegistration.cpp src/QmlRegistration.h
    src/QmlTypes.cpp src/QmlTypes.h
    src/ThumbnailProvider.cpp src/ThumbnailProvider.h
    src/ViewSettings.cpp src/ViewSettings.h)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
# The module's qmldir and qmltypes go to <build>/qml/MacFiles, the import path qmllint and
# qmlls use; left at the default they land in <build> itself. The engine looks in an
# executable's own folder before the compiled-in module, so a qmldir in <build>/MacFiles would
# shadow it: keep the module out of the executables' folder.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)
qt_add_qml_module(macfiles_ui
    URI MacFiles
    NO_PLUGIN
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/AppMenuBar.qml
        qml/Sidebar.qml
        qml/SidebarBookmarks.qml
        qml/ContentHeader.qml
        qml/PathBar.qml
        qml/LocationEntry.qml
        qml/FileView.qml
        qml/RubberBand.qml
        qml/EmptyState.qml
        qml/SearchFilters.qml
        qml/SearchingBar.qml
        qml/FileItem.qml
        qml/FileRow.qml
        qml/FileCell.qml
        qml/ListHeader.qml
        qml/FileActions.qml
        qml/FileMenus.qml
        qml/NameDialog.qml
        qml/ConflictDialog.qml
        qml/EmptyTrashDialog.qml
        qml/PropertiesDialog.qml
        qml/SettingsWindow.qml
        qml/FullDiskAccessDialog.qml
        qml/FullDiskAccessGuide.qml
        qml/GnomeThemeImport.qml
        qml/IconThemePicker.qml
        qml/components/Icon.qml
        qml/components/FileThumbnail.qml
        qml/components/HeaderButton.qml
        qml/components/SidebarRow.qml
        qml/components/SidebarSeparator.qml
        qml/components/ThemeCard.qml
        qml/components/IconThemeCard.qml
        qml/components/TextButton.qml
        qml/components/CheckButton.qml
        qml/components/FilterChip.qml
        qml/components/DialogCard.qml
        qml/components/Toast.qml
        qml/components/StateLayer.qml
        qml/components/WindowDragArea.qml
        qml/components/PopoverMenu.qml)
qt_add_resources(macfiles_ui "icons" PREFIX "/icons" BASE assets/icons FILES
    assets/icons/nautilus-edit-find.svg
    assets/icons/nautilus-folder-search-symbolic.svg
    assets/icons/nautilus-search-filters-symbolic.svg
    assets/icons/rich-text-symbolic.svg
    assets/icons/paper-symbolic.svg
    assets/icons/image-print-symbolic.svg
    assets/icons/edit-clear-symbolic.svg
    assets/icons/audio-x-generic-symbolic.svg
    assets/icons/x-office-spreadsheet-symbolic.svg
    assets/icons/camera-video-symbolic.svg
    assets/icons/go-previous-symbolic.svg
    assets/icons/go-next-symbolic.svg
    assets/icons/user-home-symbolic.svg
    assets/icons/user-desktop-symbolic.svg
    assets/icons/folder-documents-symbolic.svg
    assets/icons/folder-download-symbolic.svg
    assets/icons/folder-pictures-symbolic.svg
    assets/icons/edit-cut-symbolic.svg
    assets/icons/edit-copy-symbolic.svg
    assets/icons/edit-paste-symbolic.svg
    assets/icons/user-trash-symbolic.svg
    assets/icons/drive-harddisk-symbolic.svg
    assets/icons/drive-removable-media-symbolic.svg
    assets/icons/media-eject-symbolic.svg
    assets/icons/folder-symbolic.svg
    assets/icons/document-properties-symbolic.svg
    assets/icons/folder-new-symbolic.svg
    assets/icons/document-open-symbolic.svg
    assets/icons/edit-select-all-symbolic.svg
    assets/icons/document-edit-symbolic.svg
    assets/icons/go-jump-symbolic.svg
    assets/icons/system-file-manager-symbolic.svg
    assets/icons/folder.svg
    assets/icons/text-x-generic.svg
    assets/icons/application-certificate.svg
    assets/icons/application-x-addon.svg
    assets/icons/application-x-executable.svg
    assets/icons/application-x-firmware.svg
    assets/icons/application-x-generic.svg
    assets/icons/application-x-sharedlib.svg
    assets/icons/audio-x-generic.svg
    assets/icons/folder-documents.svg
    assets/icons/folder-download.svg
    assets/icons/folder-music.svg
    assets/icons/folder-pictures.svg
    assets/icons/folder-publicshare.svg
    assets/icons/folder-videos.svg
    assets/icons/font-x-generic.svg
    assets/icons/image-x-generic.svg
    assets/icons/model.svg
    assets/icons/object-select-symbolic.svg
    assets/icons/package-x-generic.svg
    assets/icons/pan-down-symbolic.svg
    assets/icons/pan-up-symbolic.svg
    assets/icons/text-html.svg
    assets/icons/text-x-preview.svg
    assets/icons/text-x-script.svg
    assets/icons/user-desktop.svg
    assets/icons/video-x-generic.svg
    assets/icons/view-grid-symbolic.svg
    assets/icons/view-list-symbolic.svg
    assets/icons/x-office-addressbook.svg
    assets/icons/x-office-document-template.svg
    assets/icons/x-office-document.svg
    assets/icons/x-office-drawing.svg
    assets/icons/x-office-presentation-template.svg
    assets/icons/x-office-presentation.svg
    assets/icons/x-office-spreadsheet-template.svg
    assets/icons/x-office-spreadsheet.svg
    assets/icons/x-package-repository.svg)
target_include_directories(macfiles_ui PUBLIC src)
target_link_libraries(macfiles_ui PUBLIC
    macfiles_core macfiles_theme macfiles_platform Qt6::Quick Qt6::Qml)

# --- fd: the search walker, fetched at build time and shipped in the bundle ------
# scripts/fetch-fd.sh pins the version and the digest of every archive.
set(FD_DIR ${CMAKE_BINARY_DIR}/third_party/fd)
if(CMAKE_OSX_ARCHITECTURES)
    set(FD_ARCHS ${CMAKE_OSX_ARCHITECTURES})
else()
    set(FD_ARCHS ${CMAKE_HOST_SYSTEM_PROCESSOR})
endif()
add_custom_command(OUTPUT ${FD_DIR}/fd
    COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/fetch-fd.sh ${FD_DIR} ${FD_ARCHS}
    DEPENDS ${CMAKE_SOURCE_DIR}/scripts/fetch-fd.sh
    COMMENT "Fetching fd"
    VERBATIM)
add_custom_target(fetch_fd DEPENDS ${FD_DIR}/fd)

# --- app ------------------------------------------------------------------------
# The icon is upstream Nautilus's, made by scripts/make-app-icon.sh.
set(app_icon ${CMAKE_SOURCE_DIR}/packaging/MacFiles.icns)
set_source_files_properties(${app_icon} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
# Licence notices of the app and the third-party assets it bundles, in Resources/licenses/<part>
# (fd's own licences are added after the build, below). scripts/package.sh checks they are there.
set(bundled_licenses
    "LICENSE|MacFiles"
    "assets/fonts/LICENSE.adwaita-fonts|adwaita-fonts"
    "assets/icons/COPYING.adwaita-icon-theme|adwaita-icon-theme"
    "assets/icons/NOTICE.nautilus-icons|nautilus-icons")
set(license_files)
foreach(entry IN LISTS bundled_licenses)
    string(REPLACE "|" ";" entry "${entry}")
    list(GET entry 0 file)
    list(GET entry 1 part)
    set_source_files_properties(${CMAKE_SOURCE_DIR}/${file}
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources/licenses/${part})
    list(APPEND license_files ${CMAKE_SOURCE_DIR}/${file})
endforeach()
qt_add_executable(MacFiles MACOSX_BUNDLE src/main.cpp ${app_icon} ${license_files})
target_link_libraries(MacFiles PRIVATE macfiles_ui)
set_target_properties(MacFiles PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "MacFiles"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.lucifer0x2.macfiles"
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_ICON_FILE MacFiles.icns
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/packaging/Info.plist.in)
add_dependencies(MacFiles fetch_fd)
add_custom_command(TARGET MacFiles POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${FD_DIR}/fd $<TARGET_FILE_DIR:MacFiles>/fd
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${FD_DIR}/licenses
        $<TARGET_BUNDLE_CONTENT_DIR:MacFiles>/Resources/licenses/fd
    VERBATIM)

# --- signing: one stable identity, so macOS keeps granted folder access ---------
# "auto" takes the self-signed "Local Code Signing" identity when the keychain has it
# (scripts/create-signing-identity.sh makes one), else signs ad hoc. Any identity name or
# SHA-1 works, "-" forces ad hoc. See README, "Signing".
set(MACFILES_SIGN_IDENTITY "auto" CACHE STRING
    "Code-signing identity for the app: auto, an identity name or SHA-1, or - for ad hoc")
set(sign_identity "${MACFILES_SIGN_IDENTITY}")
if(sign_identity STREQUAL "auto")
    execute_process(COMMAND security find-identity -v -p codesigning
        OUTPUT_VARIABLE found_identities ERROR_QUIET)
    if(found_identities MATCHES "\"Local Code Signing\"")
        set(sign_identity "Local Code Signing")
    else()
        set(sign_identity "-")
        message(WARNING "No \"Local Code Signing\" identity in the keychain: the app is signed ad hoc, "
            "so macOS asks for folder access again after every build. "
            "Run scripts/create-signing-identity.sh once, or set MACFILES_SIGN_IDENTITY.")
    endif()
endif()
message(STATUS "Signing MacFiles.app with: ${sign_identity}")
# Runs on every build, so a bundle changed without relinking (resources, Info.plist) is
# signed again; it does nothing while the signature is valid.
add_custom_target(sign_app ALL
    COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/sign-bundle.sh --if-needed
        $<TARGET_BUNDLE_DIR:MacFiles> "${sign_identity}"
    COMMENT "Signing MacFiles.app"
    VERBATIM)
add_dependencies(sign_app MacFiles)
# A self-contained, signed copy of the app (Qt inside) and a disk image of it, in <build>/package.
add_custom_target(package_app
    COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/package.sh ${CMAKE_BINARY_DIR} "${sign_identity}"
    COMMENT "Packaging MacFiles.app"
    VERBATIM)
add_dependencies(package_app sign_app)

# --- tests ----------------------------------------------------------------------
enable_testing()
# Includes that cross a layer boundary (docs/ARCHITECTURE.md); Qt headers are looked up in
# this Qt to find their module.
add_test(NAME check_layers
    COMMAND bash ${CMAKE_SOURCE_DIR}/scripts/check-layers.sh
        --root ${CMAKE_SOURCE_DIR}
        --qt-headers ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}
        --qt-libs ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_LIBS})
qt_add_executable(tst_theme tests/tst_theme.cpp)
target_link_libraries(tst_theme PRIVATE macfiles_theme Qt6::Test)
add_test(NAME tst_theme COMMAND tst_theme)

qt_add_executable(tst_gnome_import tests/tst_gnome_import.cpp)
target_link_libraries(tst_gnome_import PRIVATE macfiles_theme Qt6::Test)
add_test(NAME tst_gnome_import COMMAND tst_gnome_import)

qt_add_executable(tst_icontheme tests/tst_icontheme.cpp)
target_link_libraries(tst_icontheme PRIVATE macfiles_core Qt6::Test)
add_test(NAME tst_icontheme COMMAND tst_icontheme)

qt_add_executable(tst_fileops tests/tst_fileops.cpp)
target_link_libraries(tst_fileops PRIVATE macfiles_core Qt6::Test)
add_test(NAME tst_fileops COMMAND tst_fileops)

# The UI cases, by area; they share the fixture in tests/UiCase.h.
foreach(ui_test tst_ui tst_ui_dialogs tst_ui_navigation tst_ui_search tst_ui_settings)
    qt_add_executable(${ui_test} tests/${ui_test}.cpp)
    target_link_libraries(${ui_test} PRIVATE macfiles_ui Qt6::Test Qt6::Widgets)
    target_compile_definitions(${ui_test} PRIVATE FD_PROGRAM="${FD_DIR}/fd")
    add_dependencies(${ui_test} fetch_fd)
    add_test(NAME ${ui_test} COMMAND ${ui_test})
endforeach()

qt_add_executable(tst_folder tests/tst_folder.cpp)
target_link_libraries(tst_folder PRIVATE macfiles_core Qt6::Test)
target_compile_definitions(tst_folder PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME tst_folder COMMAND tst_folder)

qt_add_executable(tst_trash tests/tst_trash.cpp)
target_link_libraries(tst_trash PRIVATE macfiles_ui Qt6::Test)
add_test(NAME tst_trash COMMAND tst_trash)

qt_add_executable(tst_access tests/tst_access.cpp)
target_link_libraries(tst_access PRIVATE macfiles_ui Qt6::Test)
add_test(NAME tst_access COMMAND tst_access)

qt_add_executable(tst_views tests/tst_views.cpp)
target_link_libraries(tst_views PRIVATE macfiles_ui Qt6::Test Qt6::Widgets)
add_test(NAME tst_views COMMAND tst_views)

qt_add_executable(tst_search tests/tst_search.cpp)
target_link_libraries(tst_search PRIVATE macfiles_core Qt6::Test)
target_compile_definitions(tst_search PRIVATE FD_PROGRAM="${FD_DIR}/fd")
add_dependencies(tst_search fetch_fd)
add_test(NAME tst_search COMMAND tst_search)

# Not a test: run by hand to compare scrolling cost (see the file's header).
qt_add_executable(bench_scroll tests/bench_scroll.cpp)
target_link_libraries(bench_scroll PRIVATE macfiles_ui Qt6::Test Qt6::Widgets)
