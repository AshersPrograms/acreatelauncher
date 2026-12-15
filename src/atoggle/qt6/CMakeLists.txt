cmake_minimum_required(VERSION 3.16)

project(atoggle VERSION 0.1.0 LANGUAGES CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "atoggle requires Linux")
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Core)
include(GNUInstallDirs)

add_executable(atoggle main.cpp process.cpp windows.cpp toggle.cpp atoggle.h)
target_compile_features(atoggle PRIVATE cxx_std_17)
target_compile_definitions(atoggle PRIVATE ATOGGLE_VERSION="${PROJECT_VERSION}")
target_link_libraries(atoggle PRIVATE Qt6::Core)

install(TARGETS atoggle RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
