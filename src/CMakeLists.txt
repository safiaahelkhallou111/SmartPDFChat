cmake_minimum_required(VERSION 3.16)
project(SmartPDFChat VERSION 0.3 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Sql Svg)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp              mainwindow.h
    sidebarwidget.cpp           sidebarwidget.h
    dashboardwidget.cpp         dashboardwidget.h
    authwindow.cpp              authwindow.h
    logindialog.cpp             logindialog.h       logindialog.ui
    signupwidget.cpp            signupwidget.h
    welcomewidget.cpp           welcomewidget.h
    loginwidget.cpp             loginwidget.h
    chatwidget.cpp              chatwidget.h
    apiclient.cpp               apiclient.h
    pdfattachmentbar.cpp        pdfattachmentbar.h
    databasemanager.cpp         databasemanager.h
    # Phase 2 NEW
    markdownrenderer.cpp        markdownrenderer.h
    sessionmanager.cpp          sessionmanager.h
    noteswidget.cpp             noteswidget.h
    resources.qrc
)

qt_add_executable(SmartPDFChat ${PROJECT_SOURCES})
target_link_libraries(SmartPDFChat PRIVATE Qt6::Widgets Qt6::Network Qt6::Sql Qt6::Svg)
set_target_properties(SmartPDFChat PROPERTIES WIN32_EXECUTABLE OFF MACOSX_BUNDLE ON)
