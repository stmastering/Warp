cmake_minimum_required(VERSION 3.21)
project(AutoportraitWarp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(AutoportraitWarp
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/ImageCanvas.h
    src/ImageCanvas.cpp
    src/WarpEngine.h
    src/WarpEngine.cpp
)

target_link_libraries(AutoportraitWarp PRIVATE Qt6::Widgets)
target_include_directories(AutoportraitWarp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(AutoportraitWarp PRIVATE /W4 /permissive-)
else()
    target_compile_options(AutoportraitWarp PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS AutoportraitWarp BUNDLE DESTINATION . RUNTIME DESTINATION bin)
