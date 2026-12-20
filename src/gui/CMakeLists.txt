# Qt 6 Widgets executable 'RouterSimulator'. Add every new .cpp file to this list.
find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

add_library(routergui STATIC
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
)

target_link_libraries(routergui PUBLIC routercore Qt6::Widgets)
add_executable(RouterSimulator ../main.cpp resources.qrc)

target_link_libraries(RouterSimulator PRIVATE routergui)
