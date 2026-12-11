add_executable(
    domkrat3d_tests
    source/test_main.cpp
    source/test_math.cpp
    source/test_geometry.cpp
    source/test_core.cpp
    source/test_assets.cpp
    source/test_audio.cpp
    source/test_scene.cpp
    source/test_game.cpp
)

target_compile_features(domkrat3d_tests PRIVATE cxx_std_20)
target_include_directories(domkrat3d_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(domkrat3d_tests PRIVATE domkrat3d::core $<BUILD_INTERFACE:domkrat3d::warnings>)

add_test(NAME domkrat3d_tests COMMAND domkrat3d_tests)

if(TARGET shard_run_logic)
    target_sources(domkrat3d_tests PRIVATE source/test_demo.cpp)
    target_link_libraries(domkrat3d_tests PRIVATE shard_run_logic)
    target_include_directories(domkrat3d_tests PRIVATE "${PROJECT_SOURCE_DIR}/examples/shard_run")
endif()
