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
    add_executable(math_tests tests/math_tests.cpp)
    target_link_libraries(math_tests PRIVATE construct3d_core)
    add_test(NAME math_tests COMMAND math_tests)
endif()

option(ENABLE_COVERAGE "Measure line coverage with GCC and gcovr" OFF)
if(ENABLE_COVERAGE)
    if(NOT BUILD_TESTING OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "ENABLE_COVERAGE requires BUILD_TESTING and the GNU C++ compiler.")
    endif()

    find_program(GCOVR_EXECUTABLE NAMES gcovr)
    if(NOT GCOVR_EXECUTABLE)
        message(FATAL_ERROR "Install gcovr or set GCOVR_EXECUTABLE to its path.")
    endif()
    execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -print-prog-name=gcov
                    OUTPUT_VARIABLE GCOV_EXECUTABLE OUTPUT_STRIP_TRAILING_WHITESPACE)

    foreach(target IN ITEMS construct3d_core gui_app math_tests)
        target_compile_options(${target} PRIVATE -O0 -g --coverage -fprofile-abs-path)
    endforeach()
    target_link_options(construct3d_core INTERFACE --coverage)

    add_custom_target(coverage
        COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/reset_coverage.cmake"
        COMMAND "${CMAKE_CTEST_COMMAND}" -C "$<CONFIG>" --output-on-failure
        COMMAND "${GCOVR_EXECUTABLE}"
                --root "${CMAKE_CURRENT_SOURCE_DIR}"
                --exclude "(^|.*/)tests/[^/]+[.]cpp$"
                --gcov-executable "${GCOV_EXECUTABLE}"
                --txt "${CMAKE_BINARY_DIR}/coverage.txt"
                --html "${CMAKE_BINARY_DIR}/coverage.html"
                --print-summary "${CMAKE_BINARY_DIR}"
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        DEPENDS gui_app math_tests
        VERBATIM)
endif()
