cmake_minimum_required(VERSION 3.16)
project(ForestRally1980 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
)
FetchContent_MakeAvailable(raylib)

add_executable(forest_rally_1980 main.cpp)
target_link_libraries(forest_rally_1980 PRIVATE raylib)

if(WIN32)
    target_link_libraries(forest_rally_1980 PRIVATE winmm)
elseif(APPLE)
    target_link_libraries(forest_rally_1980 PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()
