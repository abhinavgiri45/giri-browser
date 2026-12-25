cmake_minimum_required(VERSION 3.25)
project(GiriBrowser VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "Install prefix" FORCE)
endif()
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets WebEngineWidgets WebEngineCore)
find_package(SQLite3 REQUIRED)
include(CTest)

qt_add_executable(giri-browser
    src/main.cpp
    src/browser_window.cpp
    src/browser_window.hpp
    src/browser_store.cpp
    src/browser_store.hpp
    src/browser_logic.cpp
    src/browser_logic.hpp
    resources/giri-browser.qrc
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

if(BUILD_TESTING)
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    qt_add_executable(giri-browser-tests
        tests/browser_tests.cpp
        src/browser_logic.cpp
        src/browser_logic.hpp
        src/browser_store.cpp
        src/browser_store.hpp
    )
    target_link_libraries(giri-browser-tests PRIVATE
        Qt6::Core Qt6::Test SQLite::SQLite3
    )
    target_compile_options(giri-browser-tests PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Werror>
    )
    add_test(NAME giri-browser-tests COMMAND giri-browser-tests)
endif()

install(TARGETS giri-browser
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES packaging/giri-browser.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
install(FILES packaging/copyright
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/giri-browser
)
foreach(icon_size 48 64 128 256 512)
    install(FILES "assets/icons/hicolor/${icon_size}x${icon_size}/apps/giri-browser.png"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/${icon_size}x${icon_size}/apps"
    )
endforeach()

set(CPACK_PACKAGE_NAME "giri-browser")
set(CPACK_PACKAGE_VENDOR "Giri OS")
set(CPACK_PACKAGE_CONTACT "Giri OS")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Native web browser for Giri OS")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_FILE_NAME "giri-browser_${PROJECT_VERSION}_amd64")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Giri OS")
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libqt6widgets6, libqt6webenginewidgets6, libqt6webenginecore6, libsqlite3-0")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_GENERATOR "DEB")
include(CPack)
