cmake_minimum_required(VERSION 3.16)
project(BGC_NWDS_ALL LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 COMPONENTS Quick QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 COMPONENTS Quick REQUIRED)
endif()

add_executable(bgc_nwds main.cpp)

if(Qt6_FOUND)
    qt_add_qml_module(bgc_nwds
        URI BgcNwds
        VERSION 1.0
        QML_FILES Main.qml
    )
    target_link_libraries(bgc_nwds PRIVATE Qt6::Quick)
else()
    target_link_libraries(bgc_nwds PRIVATE Qt5::Quick)
endif()
