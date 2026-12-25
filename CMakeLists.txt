cmake_minimum_required(VERSION 3.25)
project(GiriBrowser VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets WebEngineWidgets WebEngineCore)
find_package(SQLite3 REQUIRED)

qt_add_executable(giri-browser
    src/main.cpp
    src/browser_window.cpp
    src/browser_window.hpp
    src/browser_store.cpp
    src/browser_store.hpp
)

target_link_libraries(giri-browser PRIVATE
    Qt6::Widgets
    Qt6::WebEngineWidgets
    Qt6::WebEngineCore
    SQLite::SQLite3
)

target_compile_options(giri-browser PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Werror>
)

install(TARGETS giri-browser
    RUNTIME DESTINATION bin
)
