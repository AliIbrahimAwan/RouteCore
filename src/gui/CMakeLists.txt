# Qt 6 Widgets executable 'RouterSimulator'. Add every new .cpp file to this list.
find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_executable(RouterSimulator
    ../main.cpp
    MainWindow.cpp
    TopologyView.cpp
    NodeItem.cpp
    RouterItem.cpp
    DeviceItem.cpp
    LinkItem.cpp
    RoutingTableDialog.cpp
    PacketPanel.cpp
    StatisticsPanel.cpp
    MstPanel.cpp
    FailurePanel.cpp
    LogConsole.cpp
    resources.qrc
)

target_link_libraries(RouterSimulator PRIVATE routercore Qt6::Widgets)
