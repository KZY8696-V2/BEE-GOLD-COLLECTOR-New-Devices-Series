cmake_minimum_required(VERSION 3.16)
project(BGC_NWDS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(bgc_nwds bgc_nwds.cpp)

if(WIN32)
    target_link_libraries(bgc_nwds PRIVATE shell32)
endif()
