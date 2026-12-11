set(
    DOMKRAT3D_CORE_SOURCES
    core/error.cpp
    core/log.cpp
    core/random.cpp
    core/time.cpp
    assets/mesh.cpp
    assets/mesh_factory.cpp
    assets/texture.cpp
    assets/obj_loader.cpp
    assets/image_loader.cpp
    audio/audio.cpp
    audio/mixer.cpp
    audio/synth.cpp
    audio/wav.cpp
    game/cli.cpp
    game/input.cpp
    game/particles.cpp
    game/player.cpp
    scene/camera.cpp
    scene/camera_rig.cpp
    scene/camera_cutscene.cpp
    scene/culling.cpp
    scene/scene.cpp
    render/frame.cpp
    render/null_renderer.cpp
    render/post_fx.cpp
    render/screenshot.cpp
    render/ui.cpp
)

add_library(domkrat3d_core STATIC ${DOMKRAT3D_CORE_SOURCES})
add_library(domkrat3d::core ALIAS domkrat3d_core)

target_compile_features(domkrat3d_core PUBLIC cxx_std_20)
target_include_directories(
    domkrat3d_core
    PUBLIC
        "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)
target_link_libraries(domkrat3d_core PRIVATE $<BUILD_INTERFACE:domkrat3d::warnings>)
set_target_properties(domkrat3d_core PROPERTIES OUTPUT_NAME domkrat3d_core EXPORT_NAME core)

if(DOMKRAT3D_BUILD_RUNTIME)
    set(
        DOMKRAT3D_ENGINE_SOURCES
        engine/application.cpp
        engine/audio_engine.cpp
        platform/glfw_window.cpp
        engine/vulkan/vulkan_common.cpp
        engine/vulkan/vulkan_device.cpp
        engine/vulkan/vulkan_swapchain.cpp
        engine/vulkan/vulkan_renderer.cpp
    )

    include("${PROJECT_SOURCE_DIR}/cmake/Shaders.cmake")

    find_package(ALSA QUIET)

    add_library(domkrat3d_engine STATIC ${DOMKRAT3D_ENGINE_SOURCES})
    add_library(domkrat3d::engine ALIAS domkrat3d_engine)

    target_compile_features(domkrat3d_engine PUBLIC cxx_std_20)
    target_include_directories(
        domkrat3d_engine
        PUBLIC
            "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
        PRIVATE
            "${PROJECT_SOURCE_DIR}/src"
            "${PROJECT_BINARY_DIR}/generated"
    )
    target_link_libraries(
        domkrat3d_engine
        PUBLIC domkrat3d::core
        PRIVATE Vulkan::Vulkan glfw $<BUILD_INTERFACE:domkrat3d::warnings>
    )

    if(ALSA_FOUND)
        target_compile_definitions(domkrat3d_engine PRIVATE DOMKRAT3D_HAS_ALSA=1)
        target_link_libraries(domkrat3d_engine PRIVATE ALSA::ALSA)
    endif()
    set_target_properties(domkrat3d_engine PROPERTIES OUTPUT_NAME domkrat3d_engine EXPORT_NAME engine)

    domkrat3d_compile_shaders(domkrat3d_engine)
endif()

install(
    DIRECTORY "${PROJECT_SOURCE_DIR}/include/domkrat3d"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING PATTERN "*.hpp"
)

install(
    TARGETS domkrat3d_core
    EXPORT domkrat3dTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
)

if(TARGET domkrat3d_engine)
    install(
        TARGETS domkrat3d_engine
        EXPORT domkrat3dTargets
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
endif()

install(
    EXPORT domkrat3dTargets
    NAMESPACE domkrat3d::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/domkrat3d"
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
    "${PROJECT_SOURCE_DIR}/cmake/domkrat3dConfig.cmake.in"
    "${PROJECT_BINARY_DIR}/domkrat3dConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/domkrat3d"
)
write_basic_package_version_file(
    "${PROJECT_BINARY_DIR}/domkrat3dConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(
    FILES
        "${PROJECT_BINARY_DIR}/domkrat3dConfig.cmake"
        "${PROJECT_BINARY_DIR}/domkrat3dConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/domkrat3d"
)
