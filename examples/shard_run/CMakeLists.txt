add_library(
    shard_run_logic
    STATIC
    world_layout.cpp
    levels.cpp
    menu.cpp
    game_logic.cpp
    robot.cpp
    hud.cpp
    shard_run_game.cpp
)

target_compile_features(shard_run_logic PUBLIC cxx_std_20)
target_include_directories(shard_run_logic PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(shard_run_logic PUBLIC domkrat3d::core PRIVATE $<BUILD_INTERFACE:domkrat3d::warnings>)

if(TARGET domkrat3d_engine)
    add_executable(shard_run main.cpp)
    target_compile_features(shard_run PRIVATE cxx_std_20)
    target_link_libraries(shard_run PRIVATE shard_run_logic domkrat3d::engine)
endif()
