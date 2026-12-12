cmake_minimum_required(VERSION 3.16)

project(acreatelauncher LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(acreatelauncher_qt6
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    desktopentry.cpp
    desktopentry.h
)
target_compile_features(acreatelauncher_qt6 PRIVATE cxx_std_17)
target_link_libraries(acreatelauncher_qt6 PRIVATE Qt6::Widgets)

get_filename_component(launcher_images "${CMAKE_CURRENT_SOURCE_DIR}/../../../../img" ABSOLUTE)
qt_add_resources(acreatelauncher_qt6 launcher_images
    PREFIX "/icons"
    BASE "${launcher_images}"
    FILES "${launcher_images}/acreatelauncher.png"
)

install(TARGETS acreatelauncher_qt6 RUNTIME DESTINATION bin)
