cmake_minimum_required(VERSION 3.21)
project(Facet VERSION 0.1.2 LANGUAGES CXX)
# What Android compares to tell a newer version.
math(EXPR FACET_VERSION_CODE "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")

# The hot reload Facet is built on came with Qt 6.12, and it uses private parts of Qt.
set(QT_NO_PRIVATE_MODULE_WARNING ON) # on purpose, and all of it in src/preview
find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2 Network QmlPrivate QmlDebugPrivate)
qt_standard_project_setup(REQUIRES 6.12)

# Everything that touches Qt's private preview service is in here.
qt_add_library(preview STATIC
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
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(editor STATIC)
qt_add_qml_module(editor
    URI Facet
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/Facet
    QML_FILES qml/Main.qml qml/Tool.qml qml/Theme.qml
    SOURCES
        src/editor/file.cpp src/editor/file.h
        src/editor/highlighter.cpp src/editor/highlighter.h
        src/editor/workspace.cpp src/editor/workspace.h
    RESOURCES samples/Counter.qml
)
target_include_directories(editor PUBLIC src/editor)
target_link_libraries(editor PUBLIC preview Qt6::QuickControls2)

qt_add_executable(facet src/main.cpp)
target_link_libraries(facet PRIVATE editor editorplugin)
set_target_properties(facet PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME Facet
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE_COPYRIGHT "© 2026 Facet contributors, GPL-3.0"
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.deveshrai.facet
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
    QT_ANDROID_PACKAGE_NAME io.github.deveshrai.facet
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_APP_NAME Facet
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
    target_compile_definitions(tst_preview PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(tst_preview facet)
    add_test(NAME preview COMMAND tst_preview)

    qt_add_executable(soak EXCLUDE_FROM_ALL tests/soak.cpp) # looks for trouble: see there
    target_link_libraries(soak PRIVATE preview Qt6::Gui Qt6::Test)
    target_compile_definitions(soak PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(soak facet)

    qt_add_executable(tst_editor tests/tst_editor.cpp)
    target_link_libraries(tst_editor PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(tst_editor PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(tst_editor facet)
    add_test(NAME editor COMMAND tst_editor)

    qt_add_executable(tst_mobile tests/tst_mobile.cpp)
    target_link_libraries(tst_mobile PRIVATE editor editorplugin Qt6::Test)
    target_compile_definitions(tst_mobile PRIVATE FACET_PROGRAM="$<TARGET_FILE:facet>")
    add_dependencies(tst_mobile facet)
    add_test(NAME mobile COMMAND tst_mobile)
endif()
