cmake_minimum_required(VERSION 3.20)
project(PowerFile VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Boost.Multiprecision is header-only. It is needed only while building;
# no Boost DLL is required by end users.
find_path(BOOST_INCLUDE_DIR
    NAMES boost/multiprecision/cpp_int.hpp
    HINTS ${BOOST_ROOT} ENV BOOST_ROOT
    PATH_SUFFIXES include
)
if(NOT BOOST_INCLUDE_DIR)
    message(FATAL_ERROR "Boost.Multiprecision headers not found. Set BOOST_ROOT to a Boost directory or BOOST_INCLUDE_DIR to its include directory.")
endif()

add_executable(powerfile src/main.cpp)
target_include_directories(powerfile PRIVATE "${BOOST_INCLUDE_DIR}")

if(MSVC)
    # Statically link the MSVC runtime so the installed app does not require
    # the user to install the Visual C++ Redistributable separately.
    set_property(TARGET powerfile PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(powerfile PRIVATE /O2 /W4 /EHsc /utf-8)
else()
    target_compile_options(powerfile PRIVATE -O3 -Wall -Wextra -Wpedantic)
endif()

include(GNUInstallDirs)
install(TARGETS powerfile RUNTIME DESTINATION .)
install(FILES README_USER.md SPEC.md DESTINATION docs)

set(CPACK_PACKAGE_NAME "PowerFile")
set(CPACK_PACKAGE_VENDOR "PowerFile Project")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "PowerFile standalone file processing utility")
set(CPACK_GENERATOR "ZIP")
include(CPack)
