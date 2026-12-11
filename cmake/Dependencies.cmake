find_package(Vulkan QUIET)

if(NOT Vulkan_FOUND)
    find_path(DOMKRAT3D_VULKAN_INCLUDE_DIR vulkan/vulkan.h HINTS "$ENV{VULKAN_SDK}/include")
    find_library(DOMKRAT3D_VULKAN_LIBRARY NAMES vulkan vulkan-1 HINTS "$ENV{VULKAN_SDK}/lib")

    if(DOMKRAT3D_VULKAN_INCLUDE_DIR AND DOMKRAT3D_VULKAN_LIBRARY)
        add_library(Vulkan::Vulkan UNKNOWN IMPORTED)
        set_target_properties(
            Vulkan::Vulkan PROPERTIES
            IMPORTED_LOCATION "${DOMKRAT3D_VULKAN_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${DOMKRAT3D_VULKAN_INCLUDE_DIR}"
        )
    endif()
endif()

if(NOT TARGET Vulkan::Vulkan)
    message(
        FATAL_ERROR
        "Vulkan was not found. Install vulkan-loader/vulkan-headers and GLFW, or configure with "
        "-DDOMKRAT3D_BUILD_RUNTIME=OFF to build only the portable core and demo logic."
    )
endif()

if(DOMKRAT3D_GLFW_LIBRARY)
    add_library(glfw SHARED IMPORTED)
    set_target_properties(
        glfw PROPERTIES
        IMPORTED_LOCATION "${DOMKRAT3D_GLFW_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${DOMKRAT3D_GLFW_INCLUDE_DIR}"
    )
endif()

if(NOT TARGET glfw)
    find_package(glfw3 3.3 CONFIG QUIET)
endif()

if(NOT TARGET glfw)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(GLFW3 QUIET IMPORTED_TARGET glfw3)
        if(TARGET PkgConfig::GLFW3)
            add_library(glfw ALIAS PkgConfig::GLFW3)
        endif()
    endif()
endif()

if(NOT TARGET glfw)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glfw)
endif()
