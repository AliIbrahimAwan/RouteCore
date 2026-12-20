# Unit tests: one executable 'router_tests' (doctest), run with ctest.
# Add every new test_*.cpp file to this list.
# Needed because newer CMake (4.x) rejects doctest's old minimum version.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.12)
FetchContent_MakeAvailable(doctest)

add_executable(router_tests
    test_main.cpp
    test_minheap.cpp
    test_hashtable.cpp
    test_disjointset.cpp
    test_queue.cpp
    test_sorting.cpp
    test_graph.cpp
    test_dijkstra.cpp
    test_mst.cpp
    test_device.cpp
    test_network.cpp
    test_simulator.cpp
    test_failure.cpp
    test_topologyio.cpp
    test_packetio.cpp
)

target_compile_definitions(router_tests PRIVATE SAMPLE_DIR="${PROJECT_SOURCE_DIR}/data")
target_link_libraries(router_tests PRIVATE routercore doctest::doctest)
add_test(NAME router_tests COMMAND router_tests)

if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_executable(statistics_gui_tests test_statistics_gui.cpp ../src/gui/StatisticsPanel.cpp)
    target_include_directories(statistics_gui_tests PRIVATE ../src/gui)
    target_link_libraries(statistics_gui_tests PRIVATE routercore Qt6::Widgets doctest::doctest)
    add_test(NAME statistics_gui_tests COMMAND statistics_gui_tests -platform offscreen)
endif()
