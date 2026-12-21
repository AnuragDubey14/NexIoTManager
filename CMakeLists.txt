
cmake_minimum_required(VERSION 3.21)

project(NexIoTManager VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS
    Quick
    Mqtt
    Network
)

qt_standard_project_setup(REQUIRES 6.10)

# Imported Figma content
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

qt_add_executable(appNexIoTManager
    main.cpp
)

qt_add_qml_module(appNexIoTManager
    URI NexIoTManager
    VERSION 1.0
    QML_FILES
        Main.qml
        SOURCES src/services/mqttservice.h
        SOURCES src/services/mqttservice.cpp
        SOURCES src/model/MqttConfig.cpp
        SOURCES src/model/MqttConfig.h
)

set_target_properties(appNexIoTManager PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING
        ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

target_link_libraries(appNexIoTManager
    PRIVATE
        Qt6::Quick
        Qt6::Mqtt
        Qt6::Network
)

include(GNUInstallDirs)

install(TARGETS appNexIoTManager
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
