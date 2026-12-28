cmake_minimum_required(VERSION 3.21)
project(TasksApp VERSION 1.0 LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appTasks main.cpp)

qt_add_qml_module(appTasks
    URI TasksApp
    SOURCES taskstore.h
    QML_FILES
        qml/Main.qml
        qml/TaskRow.qml
        qml/TasksPage.qml
)
target_include_directories(appTasks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(appTasks PRIVATE Qt6::Quick Qt6::QuickControls2)
