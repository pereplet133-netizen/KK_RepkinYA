cmake_minimum_required(VERSION 3.24)

# Подключаем vcpkg toolchain до project()
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

project(ContentApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

find_path(LEVELDB_INCLUDE_DIR NAMES leveldb/db.h)
find_library(LEVELDB_LIBRARY NAMES leveldb)

add_executable(ContentApp
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp

    src/Db.h
    src/Db.cpp
    src/ImageStore.h
    src/ImageStore.cpp

    src/Blog.h
    src/BlogRepository.h
    src/BlogRepository.cpp

    src/Post.h
    src/PostRepository.h
    src/PostRepository.cpp
)

target_include_directories(ContentApp PRIVATE ${LEVELDB_INCLUDE_DIR})
target_link_libraries(ContentApp PRIVATE Qt6::Widgets ${LEVELDB_LIBRARY})

set_target_properties(ContentApp PROPERTIES
    WIN32_EXECUTABLE TRUE
)