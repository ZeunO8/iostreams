cmake_minimum_required(VERSION 3.2.1...4.8.8)

project(iostreams VERSION 1.3.3.5)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/iostreams/version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/include/iostreams/version.h
)

add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
add_compile_definitions(_WINSOCK_DEPRECATED_NO_WARNINGS)
set(BUILD_SHARED_LIBS OFF)
set(ENABLE_TEST OFF)
set(ENABLE_COVERAGE OFF)
set(ENABLE_INSTALL OFF)

include(FetchContent)

set(ZSEC_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ZSEC_BUILD_IO ON CACHE BOOL "" FORCE)
set(ZSEC_BUILD_ARCHIVE OFF CACHE BOOL "" FORCE)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../zsec/CMakeLists.txt)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../zsec ${CMAKE_CURRENT_BINARY_DIR}/zsec)
else()
    FetchContent_Declare(zsec
        GIT_REPOSITORY git@github.com:microZeus/zsec.git
        GIT_TAG main
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(zsec)
endif()

set(ZCIO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../zcio/CMakeLists.txt)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../zcio ${CMAKE_CURRENT_BINARY_DIR}/zcio)
else()
    FetchContent_Declare(zcio
        GIT_REPOSITORY git@github.com:microZeus/zcio.git
        GIT_TAG main
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(zcio)
endif()

file(GLOB IOSTREAMS_SOURCES src/*.cpp)

set(C_API_SOURCES src/c_api.cpp)

add_library(iostreams STATIC ${IOSTREAMS_SOURCES} ${C_API_SOURCES})
target_include_directories(iostreams PUBLIC include ${CMAKE_CURRENT_BINARY_DIR}/include)

target_compile_features(iostreams PRIVATE cxx_std_20)

if(IOS OR CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(IOS TRUE)
    add_compile_definitions(IOS)
endif()

target_include_directories(iostreams PUBLIC include)
target_link_libraries(iostreams PUBLIC zsec_io PRIVATE zcio)

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(iostreams PRIVATE -Wno-deprecated-declarations)
endif()

message(STATUS "FetchContent: Catch2")
FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.6.0
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(Catch2)

include(./Tests.cmake)
