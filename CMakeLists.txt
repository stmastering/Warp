cmake_minimum_required(VERSION 3.21)
project(AutoportraitWarp VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(CTest)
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

if(BUILD_TESTING)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
    qt_add_executable(WarpEngineTests
        tests/WarpEngineTests.cpp
        src/WarpEngine.h
        src/WarpEngine.cpp
    )
    target_link_libraries(WarpEngineTests PRIVATE Qt6::Test Qt6::Gui)
    target_include_directories(WarpEngineTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME WarpEngineTests COMMAND WarpEngineTests)
endif()

install(TARGETS AutoportraitWarp BUNDLE DESTINATION . RUNTIME DESTINATION bin)
