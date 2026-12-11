cmake_minimum_required(VERSION 3.21)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds are not supported. Use a build directory or a preset.")
endif()

project(
    domkrat3d
    VERSION 0.1.0
    DESCRIPTION "A small Vulkan engine with a PS2-era low-poly soul"
    HOMEPAGE_URL "https://github.com/alexeev-prog/domkrat3d"
    LANGUAGES CXX
)

include(GNUInstallDirs)
include(cmake/Options.cmake)
include(cmake/Warnings.cmake)

if(DOMKRAT3D_BUILD_RUNTIME)
    include(cmake/Dependencies.cmake)
endif()

add_subdirectory(src)

if(DOMKRAT3D_BUILD_DEMO)
    add_subdirectory(examples/shard_run)
endif()

if(DOMKRAT3D_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(DOMKRAT3D_BUILD_DOCS)
    add_subdirectory(docs)
endif()
