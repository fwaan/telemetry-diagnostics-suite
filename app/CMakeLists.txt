cmake_minimum_required(VERSION 3.16)

project(app VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2 Graphs Svg)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appapp
    main.cpp
)

if(WIN32)
    target_sources(appapp PRIVATE appicon.rc)
endif()

set_source_files_properties(MockData.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appapp
    URI app
    QML_FILES
    Main.qml
        DeviceSidebar.qml
        DeviceOverview.qml
        MockData.qml
        StartSessionDialog.qml
        SessionBar.qml
        SensorDetail.qml
        SensorFormDialog.qml
        DeviceFormDialog.qml
        Theme.qml
        TopBar.qml
        Card.qml
        StatusChip.qml
        AppButton.qml
        KpiTile.qml
        SensorCard.qml
    RESOURCES
        logo.svg
        appicon.png
        SOURCES SensorListModel.hpp
        SensorListModel.cpp
    fakes/InMemoryQueue.hpp
    fakes/FakeDataSource.hpp
    fakes/FakeDataSource.cpp
    catalog/DeviceInfo.hpp
    catalog/DeviceCatalog.hpp
    fakes/InMemoryDeviceCatalog.hpp
    fakes/InMemoryDeviceCatalog.cpp
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appapp PROPERTIES
    #    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appapp
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appapp
    PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Graphs Qt6::Svg core_lib
)

install(TARGETS appapp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
