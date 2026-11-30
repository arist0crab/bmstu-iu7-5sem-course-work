cmake_minimum_required(VERSION 3.16)
project(Construct3D LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
    Commands/*.cpp Exceptions/*.cpp Facade/*.cpp Managers/*.cpp
    Objects/*.cpp Scene/*.cpp Visitors/*.cpp)
file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
    Commands/*.hpp Exceptions/*.hpp Facade/*.hpp Managers/*.hpp
    Objects/*.hpp Scene/*.hpp Visitors/*.hpp UI/*.hpp)
set(INCLUDE_DIRS "")
foreach(header IN LISTS HEADERS)
    get_filename_component(directory "${header}" DIRECTORY)
    list(APPEND INCLUDE_DIRS "${directory}")
endforeach()
list(REMOVE_DUPLICATES INCLUDE_DIRS)

add_library(construct3d_core STATIC ${CORE_SOURCES})
target_include_directories(construct3d_core PUBLIC ${INCLUDE_DIRS})
target_link_libraries(construct3d_core PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)

add_executable(gui_app UI/main.cpp UI/mainwindow.cpp)
target_link_libraries(gui_app PRIVATE construct3d_core)
if(MSVC)
    target_compile_options(construct3d_core PUBLIC /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(scene_tests tests/scene_tests.cpp UI/mainwindow.cpp)
    target_link_libraries(scene_tests PRIVATE construct3d_core)
    add_test(NAME scene_tests COMMAND scene_tests)
    set_tests_properties(scene_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
