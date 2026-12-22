cmake_minimum_required(VERSION 3.17)

project(yutovo-editor LANGUAGES CXX C)

set(PROJECT_LICENSE "GPL-3.0-only")

message(STATUS "Project license: ${PROJECT_LICENSE}")
message(STATUS "CXX Compiler ID: ${CMAKE_CXX_COMPILER_ID}")

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(DEBUG)
else()
    add_compile_definitions(RELEASE)
endif()

if ((NOT DEFINED EMSCRIPTEN) AND (CMAKE_BUILD_TYPE STREQUAL "Debug") AND (NOT WIN32))
    add_compile_definitions(TEST)
endif()

if(WIN32)
    if(NOT DEFINED ENV{VCPKG_ROOT} OR NOT EXISTS "$ENV{VCPKG_ROOT}")
        message(FATAL_ERROR "VCPKG_ROOT is not set or does not exist ('$ENV{VCPKG_ROOT}'). Point it to your vcpkg checkout with the dependencies installed.")
    endif()
	set(INSTALL_PATH "$ENV{VCPKG_ROOT}/installed/x64-windows")
    set(PKG_CONFIG_PATH "$ENV{VCPKG_ROOT}/installed/x64-windows/lib/pkgconfig")
    set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
    set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release)
    set(CMAKE_CXX_FLAGS_DEBUG "/Zi /Od")
    set(CMAKE_C_FLAGS_DEBUG "/Zi /Od")
else()
    if(NOT DEFINED ENV{YUTOVO_DEPLOY} OR NOT EXISTS "$ENV{YUTOVO_DEPLOY}")
        message(FATAL_ERROR "YUTOVO_DEPLOY is not set or does not exist ('$ENV{YUTOVO_DEPLOY}'). Build yutovo-logger/yutovo-calculator/yutovo-solver first and point YUTOVO_DEPLOY at the shared deploy directory.")
    endif()
    set(INSTALL_PATH "$ENV{YUTOVO_DEPLOY}")
endif()

set(THIRD_PARTY_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../third-party/")

# set(REMOTE_SOLVER true)
# add_compile_definitions(REMOTE_SOLVER)

option(BUILD_TESTS "Build unit tests" ON)

if (WIN32 AND BUILD_TESTS)
    #multi-config generators have an empty CMAKE_BUILD_TYPE, so Debug-only TEST would never be defined;
    #the test-support methods (Document::WaitSolver, EditorState::ToString, etc.) are required whenever tests are built
    add_compile_definitions(TEST)
endif()

add_subdirectory(src)
if((NOT DEFINED EMSCRIPTEN) AND BUILD_TESTS)
    add_subdirectory(test)
endif()
