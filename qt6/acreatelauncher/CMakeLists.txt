cmake_minimum_required(VERSION 3.16)

project(acreate-launcher-qt6 VERSION 25.10 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

qt_add_executable(acreatelauncher_qt6
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    applicationcatalog.cpp
    applicationcatalog.h
    desktopentry.cpp
    desktopentry.h
    iconcompletion.cpp
    iconcompletion.h
    launcherfile.cpp
    launcherfile.h
    launcherinvocation.cpp
    launcherinvocation.h
)
target_compile_features(acreatelauncher_qt6 PRIVATE cxx_std_17)
target_compile_definitions(acreatelauncher_qt6 PRIVATE ACREATE_LAUNCHER_VERSION="${PROJECT_VERSION}")
target_link_libraries(acreatelauncher_qt6 PRIVATE Qt6::Widgets)

get_filename_component(launcher_images "${CMAKE_CURRENT_SOURCE_DIR}/../../common/Artwork/img" ABSOLUTE)
qt_add_resources(acreatelauncher_qt6 launcher_images
    PREFIX "/icons"
    BASE "${launcher_images}"
    FILES "${launcher_images}/acreatelauncher.png"
)

install(TARGETS acreatelauncher_qt6 RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES acreatelauncher-qt6.desktop DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
install(FILES "${launcher_images}/acreatelauncher.png"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/pixmaps" RENAME acreatelauncher-qt6.png)
install(FILES ADMIN-INTEGRATION.md DESTINATION "${CMAKE_INSTALL_DOCDIR}")
install(PROGRAMS xfce-compat/exo-desktop-item-edit DESTINATION "${CMAKE_INSTALL_DOCDIR}/examples")

include(CTest)
if(BUILD_TESTING)
    add_executable(launcher_command_test
        tests/launcher_command_test.cpp
        applicationcatalog.cpp
        desktopentry.cpp
    )
    target_include_directories(launcher_command_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(launcher_command_test PRIVATE cxx_std_17)
    target_link_libraries(launcher_command_test PRIVATE Qt6::Core)
    add_test(NAME launcher_command COMMAND launcher_command_test)

    add_executable(launcher_file_test
        tests/launcher_file_test.cpp
        desktopentry.cpp
        launcherfile.cpp
        launcherinvocation.cpp
    )
    target_include_directories(launcher_file_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_features(launcher_file_test PRIVATE cxx_std_17)
    target_link_libraries(launcher_file_test PRIVATE Qt6::Core)
    add_test(NAME launcher_file COMMAND launcher_file_test)
endif()

set(CPACK_PACKAGE_VENDOR "Ashers Programs")
set(CPACK_PACKAGE_CONTACT "Ashers Programs <ashersprograms@gmail.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Qt 6 desktop launcher creator and editor")
set(CPACK_GENERATOR "TGZ")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "libglib2.0-bin, gvfs-daemons")
include(CPack)
