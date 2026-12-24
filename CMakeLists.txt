cmake_minimum_required(VERSION 3.19)
project(PvZQt LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 6.5 QUIET COMPONENTS Multimedia)

qt_standard_project_setup()

set(CMAKE_AUTORCC ON)

qt_add_executable(PvZQt
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    gamewidget.cpp
    gamewidget.h
    resources.qrc
    soundmanager.h
    soundmanager.cpp
)

target_link_libraries(PvZQt
    PRIVATE
        Qt::Core
        Qt::Widgets
)
if(TARGET Qt6::Multimedia)
    target_link_libraries(PvZQt PRIVATE Qt6::Multimedia)
    target_compile_definitions(PvZQt PRIVATE HAS_QT_MULTIMEDIA=1)
endif()

install(TARGETS PvZQt
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET PvZQt
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})