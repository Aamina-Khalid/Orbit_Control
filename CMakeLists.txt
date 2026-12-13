cmake_minimum_required(VERSION 3.16)
project(OrbitControl VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CORE_HEADERS
    core/Models.h
    core/SinglyLinkedList.h
    core/DoublyLinkedList.h
    core/CircularLinkedList.h
    core/QueueStack.h
    core/AVLTree.h
    core/HashTable.h
    core/MinHeap.h
    core/Graph.h
)

# ---- the GUI application
add_executable(OrbitControl WIN32
    main.cpp
    mainwindow.h mainwindow.cpp
    spacewidgets.h spacewidgets.cpp
    uikit.h uikit.cpp
    theme.h
    resources.qrc
    ${CORE_HEADERS}
    controller/FleetController.h controller/FleetController.cpp
)
target_include_directories(OrbitControl PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(OrbitControl PRIVATE Qt6::Widgets)

# ---- console tests for the data structures (no Qt needed)
add_executable(core_tests
    tests/core_tests.cpp
    ${CORE_HEADERS}
    controller/FleetController.h controller/FleetController.cpp
)
target_include_directories(core_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(OrbitControl PRIVATE /utf-8)
    target_compile_options(core_tests PRIVATE /utf-8)
endif()
