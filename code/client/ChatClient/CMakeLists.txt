cmake_minimum_required(VERSION 3.16)

project(ChatClient VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB PB_FILES "./proto/*.proto")

find_package(Qt6 REQUIRED COMPONENTS Widgets Network WebSockets Protobuf Multimedia)

set(PROJECT_SOURCES
        main.cpp
        mainwidget.cpp
        mainwidget.h
        mainwidget.ui
)

qt_add_executable(ChatClient
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
    model/data.h
    resource.qrc
    sessionfriendarea.h sessionfriendarea.cpp
    debug.h
    messageshowarea.h messageshowarea.cpp
    messageeditarea.h messageeditarea.cpp
    selfinfowidget.h selfinfowidget.cpp
    userinfowidget.h userinfowidget.cpp
    sessiondetailwidget.h sessiondetailwidget.cpp
    choosefrienddialog.h choosefrienddialog.cpp
    groupsessiondetailwidget.h groupsessiondetailwidget.cpp
    addfrienddialog.h addfrienddialog.cpp
    historymessagewidget.h historymessagewidget.cpp
    loginwidget.h loginwidget.cpp
    phoneloginwidget.h phoneloginwidget.cpp
    toast.h toast.cpp
    model/datacenter.h model/datacenter.cpp
    network/NetClient.h network/NetClient.cpp
    verifycodewidget.h verifycodewidget.cpp
    soundrecorder.h soundrecorder.cpp
)

qt_add_protobuf(ChatClient PROTO_FILES ${PB_FILES})

target_link_libraries(ChatClient PRIVATE Qt6::Widgets Qt6::Network Qt6::WebSockets Qt6::Protobuf Qt6::Multimedia)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(Qt6_VERSION VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.ChatClient)
endif()
set_target_properties(ChatClient PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS ChatClient
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_finalize_executable(ChatClient)
