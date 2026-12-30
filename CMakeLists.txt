cmake_minimum_required(VERSION 3.21)
project(Facet VERSION 0.6.0 LANGUAGES CXX)
# What Android compares to tell a newer version.
math(EXPR FACET_VERSION_CODE "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")

# The hot reload Facet is built on came with Qt 6.12, and it uses private parts of Qt.
set(QT_NO_PRIVATE_MODULE_WARNING ON) # on purpose, and all of it in src/preview
find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2 Network QmlPrivate QmlDebugPrivate)
qt_standard_project_setup(REQUIRES 6.12)

# Everything that touches Qt's private preview service is in here.
qt_add_library(preview STATIC
    src/preview/message.h
    src/preview/previewlink.cpp src/preview/previewlink.h
    src/preview/session.cpp src/preview/session.h
    src/preview/starter.cpp src/preview/starter.h
    src/preview/state.cpp src/preview/state.h
    src/preview/viewer.cpp src/preview/viewer.h
)
target_include_directories(preview PUBLIC src/preview)
if(APPLE)
    enable_language(OBJCXX)
    target_sources(preview PRIVATE src/preview/accessory_mac.mm)
    target_link_libraries(preview PRIVATE "-framework AppKit")
endif()
target_link_libraries(preview PUBLIC Qt6::Quick Qt6::Network PRIVATE Qt6::QmlDebugPrivate Qt6::QmlPrivate)

# The editor, apart from the program so that the tests can use it too.
file(GLOB starters RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS pages/*.qml pages/pictures/*.png)
file(GLOB classes RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS cpp/*.h cpp/*.cpp)
set_source_files_properties(${classes} PROPERTIES HEADER_FILE_ONLY TRUE SKIP_AUTOGEN TRUE) # Facet writes them, it isn't made of them
set_source_files_properties(qml/Icons.qml qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(editor STATIC)
qt_add_qml_module(editor
    URI Facet
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Facet
    QML_FILES qml/Ask.qml qml/Entry.qml qml/ExportDialog.qml qml/Icons.qml qml/Main.qml qml/MessageList.qml qml/NewFile.qml qml/Pic.qml
        qml/PlainMenu.qml qml/SearchAll.qml qml/Suggestions.qml qml/Theme.qml qml/Tool.qml qml/Toolbox.qml
    SOURCES
        src/editor/commands.cpp
        src/editor/completer.cpp src/editor/completer.h
        src/editor/cpp.cpp src/editor/cpp.h
        src/editor/drafts.cpp src/editor/drafts.h
        src/editor/edits.cpp src/editor/edits.h
        src/editor/exporter.cpp src/editor/exporter.h
        src/editor/file.cpp src/editor/file.h
        src/editor/hints.cpp src/editor/hints.h
        src/editor/highlighter.cpp src/editor/highlighter.h
        src/editor/members.cpp src/editor/members.h
        src/editor/messages.cpp src/editor/messages.h
        src/editor/native.cpp src/editor/native.h
        src/editor/scan.cpp src/editor/scan.h
        src/editor/toolbox.cpp src/editor/toolbox.h
        src/editor/types.h
        src/editor/typing.cpp
        src/editor/workspace.cpp src/editor/workspace.h
    RESOURCES samples/Counter.qml toolbox.txt src/editor/headers.txt src/editor/help.txt src/editor/types.json ${starters} ${classes}
)
target_include_directories(editor PUBLIC src/editor)
target_link_libraries(editor PUBLIC preview Qt6::QuickControls2)

qt_add_executable(facet src/main.cpp)
target_compile_definitions(facet PRIVATE FACET_VERSION="${PROJECT_VERSION}")
qt_add_resources(facet icon PREFIX / FILES icons/facet.png)
if(APPLE)
    target_sources(facet PRIVATE icons/facet.icns)
    set_source_files_properties(icons/facet.icns PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()
target_link_libraries(facet PRIVATE editor editorplugin)
set_target_properties(facet PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME Facet
    MACOSX_BUNDLE_ICON_FILE facet.icns
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_COPYRIGHT "© 2026 Facet contributors, GPL-3.0"
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.deveshrai.facet
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    QT_ANDROID_PACKAGE_NAME io.github.deveshrai.facet
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_APP_NAME Facet
    QT_ANDROID_LEGACY_PACKAGING TRUE # the libraries are unpacked on the device: the compiler among them is a program
    QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
    QT_ANDROID_VERSION_CODE ${FACET_VERSION_CODE}
)
# The viewer shows other people's QML, which may use any of these.
qt_import_qml_plugins(facet)

if(NOT ANDROID)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_preview tests/tst_preview.cpp)
    target_link_libraries(tst_preview PRIVATE preview Qt6::Test)
    target_compile_definitions(tst_preview PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>" FACET_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}")
    add_dependencies(tst_preview facet)
    add_test(NAME preview COMMAND tst_preview)

    # Makes pages/pictures again after a change to the pages: build/pictures pages pages/pictures
    qt_add_executable(pictures EXCLUDE_FROM_ALL tests/pictures.cpp)
    target_link_libraries(pictures PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Test)

    # Makes the manual's pictures of Facet: build/shots samples docs/pictures
    qt_add_executable(shots EXCLUDE_FROM_ALL tests/shots.cpp)
    target_link_libraries(shots PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(shots PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(shots facet)

    # Loads what is written in docs/: tools/check-docs.py
    qt_add_executable(documents EXCLUDE_FROM_ALL tests/documents.cpp)
    target_link_libraries(documents PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Test)

    # Exports from the command line, for tools/check-export.py
    qt_add_executable(exports EXCLUDE_FROM_ALL tests/exports.cpp)
    target_link_libraries(exports PRIVATE editor editorplugin)

    qt_add_executable(soak EXCLUDE_FROM_ALL tests/soak.cpp) # looks for trouble: see there
    target_link_libraries(soak PRIVATE preview Qt6::Gui Qt6::Test)
    target_compile_definitions(soak PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(soak facet)

    qt_add_executable(tst_editor tests/tst_editor.cpp)
    target_link_libraries(tst_editor PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(tst_editor PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(tst_editor facet)
    add_test(NAME editor COMMAND tst_editor)

    qt_add_executable(tst_cpp tests/tst_cpp.cpp)
    target_link_libraries(tst_cpp PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(tst_cpp PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>" FACET_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}")
    add_dependencies(tst_cpp facet)
    add_test(NAME cpp COMMAND tst_cpp)

    qt_add_executable(tst_code tests/tst_code.cpp)
    target_compile_definitions(tst_code PRIVATE FACET_SOURCE="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(tst_code PRIVATE editor editorplugin Qt6::Test)
    add_test(NAME code COMMAND tst_code)

    qt_add_executable(tst_mobile tests/tst_mobile.cpp)
    target_link_libraries(tst_mobile PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(tst_mobile PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(tst_mobile facet)
    add_test(NAME mobile COMMAND tst_mobile)
endif()
