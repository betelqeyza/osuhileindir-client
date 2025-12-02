# osuhileindir CMake configuration file
# Copyright (C) 2025 osuhileindir.xyz
# Licensed under GPL-3.0

cmake_minimum_required(VERSION 3.16)
project(osuhileindir VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Core Widgets Network REQUIRED)

add_executable(osuhileindir
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
	src/networkchecker.cpp
	src/networkchecker.h
    src/loginwindow.cpp
    src/loginwindow.h
    src/appwindow.cpp
    src/appwindow.h
    src/apimanager.cpp
    src/apimanager.h
    src/storagemanager.cpp
    src/storagemanager.h
    resources.qrc
)

if(WIN32)
	set(Qt6_DIR "C:/Qt/6.9.3/msvc2022_64/lib/cmake/Qt6")
    set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/app.rc")
    target_sources(osuhileindir PRIVATE ${APP_ICON_RESOURCE_WINDOWS})
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
	target_link_options(${PROJECT_NAME} PRIVATE
	$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>
	)
endif()

target_link_libraries(osuhileindir
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
)

target_compile_definitions(osuhileindir PRIVATE
	API_BASE_URL="https://osuhileindir.xyz"
	CURRENT_VERSION="${PROJECT_VERSION}"
	$<$<CONFIG:Debug>:OSUHILEINDIR_DEBUG>
)

# target_compile_definitions(osuhileindir PRIVATE API_BASE_URL="http://localhost:5000")

# Updater executable
add_executable(osuhileindir-updater
    updater/main.cpp
    updater/updatewindow.cpp
    updater/updatewindow.h
    updater/updatemanager.cpp
    updater/updatemanager.h
	resources-updater.qrc
)

if(WIN32)
    set_target_properties(osuhileindir-updater PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

target_link_libraries(osuhileindir-updater
    Qt6::Core
    Qt6::Widgets
    Qt6::Network
)

set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/app-updater.rc")
target_sources(osuhileindir-updater PRIVATE ${APP_ICON_RESOURCE_WINDOWS})


target_compile_definitions(osuhileindir-updater PRIVATE
	API_BASE_URL="https://osuhileindir.xyz"
	$<$<CONFIG:Debug>:OSUHILEINDIR_DEBUG>
	$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>
)

install(TARGETS osuhileindir osuhileindir-updater
    RUNTIME DESTINATION bin
)
