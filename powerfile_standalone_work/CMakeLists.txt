cmake_minimum_required(VERSION 3.20)
project(PowerFile VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_path(BOOST_INCLUDE_DIR
    NAMES boost/multiprecision/cpp_int.hpp
    HINTS ${BOOST_ROOT} ENV BOOST_ROOT
    PATH_SUFFIXES include
)
if(NOT BOOST_INCLUDE_DIR)
    message(FATAL_ERROR "Boost.Multiprecision headers not found. Set BOOST_ROOT or BOOST_INCLUDE_DIR.")
endif()

add_library(powerfile_core src/core.cpp src/solver.cpp)
target_include_directories(powerfile_core PUBLIC src "${BOOST_INCLUDE_DIR}")
if(MSVC)
    set_property(TARGET powerfile_core PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(powerfile_core PRIVATE /O2 /W4 /EHsc /utf-8)
else()
    target_compile_options(powerfile_core PRIVATE -O2 -Wall -Wextra -Wpedantic)
endif()

add_executable(powerfile src/main.cpp)
target_link_libraries(powerfile PRIVATE powerfile_core)
if(MSVC)
    set_property(TARGET powerfile PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(powerfile PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(powerfile PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    add_executable(powerfile_gui WIN32 src/gui_win32.cpp)
    set_target_properties(powerfile_gui PROPERTIES OUTPUT_NAME "PowerFile")
    target_link_libraries(powerfile_gui PRIVATE powerfile_core comctl32 comdlg32)
    set_property(TARGET powerfile_gui PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(powerfile_gui PRIVATE /W4 /EHsc /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(powerfile_format_tests tests/format_tests.cpp)
    target_link_libraries(powerfile_format_tests PRIVATE powerfile_core)
    if(MSVC)
        set_property(TARGET powerfile_format_tests PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        target_compile_options(powerfile_format_tests PRIVATE /W4 /EHsc /utf-8)
    endif()
    add_test(NAME powerfile_format_tests COMMAND powerfile_format_tests)
endif()

include(GNUInstallDirs)
install(TARGETS powerfile RUNTIME DESTINATION .)
if(WIN32)
    install(TARGETS powerfile_gui RUNTIME DESTINATION .)
endif()
install(FILES README_USER.md SPEC.md DESTINATION docs)


# Cross-platform benchmark harness for representative input patterns.
add_executable(powerfile_benchmarks benchmarks/benchmark.cpp)
target_link_libraries(powerfile_benchmarks PRIVATE powerfile_core)
if(WIN32)
    target_link_libraries(powerfile_benchmarks PRIVATE psapi)
endif()
if(MSVC)
    set_property(TARGET powerfile_benchmarks PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(powerfile_benchmarks PRIVATE /W4 /EHsc /utf-8)
else()
    target_compile_options(powerfile_benchmarks PRIVATE -Wall -Wextra -Wpedantic)
endif()
