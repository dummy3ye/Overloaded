set(OV_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

# ---------------------------------------------------------------- utils
add_library(overloadedUtils STATIC
    utils/Logger.cpp
    utils/FileUtils.cpp)
target_include_directories(overloadedUtils PUBLIC "${OV_SRC_ROOT}")
target_link_libraries(overloadedUtils PUBLIC glm::glm)
target_compile_definitions(overloadedUtils PRIVATE
    OVERLOADED_SOURCE_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets")
overloadedEnableWarnings(overloadedUtils)

# ---------------------------------------------------------------- game (pure logic, no GL, no window)
add_library(overloadedGame STATIC
    game/Collision.cpp
    game/Obstacle.cpp
    game/ObstacleFactory.cpp
    game/ObstacleField.cpp
    game/Player.cpp
    game/GameSession.cpp)
target_link_libraries(overloadedGame PUBLIC overloadedUtils)
overloadedEnableWarnings(overloadedGame)

# ---------------------------------------------------------------- engine (window, renderer, audio, app)
add_library(overloadedEngine STATIC
    platform/Window.cpp
    platform/Input.cpp
    renderer/GlFunctions.cpp
    renderer/Shader.cpp
    renderer/Font.cpp
    renderer/Mesh.cpp
    renderer/MeshFactory.cpp
    renderer/Framebuffer.cpp
    renderer/Camera.cpp
    renderer/HudRenderer.cpp
    renderer/Renderer.cpp
    audio/AudioEngine.cpp
    core/Backdrop.cpp
    core/Settings.cpp
    core/Application.cpp)
target_link_libraries(overloadedEngine PUBLIC overloadedGame glfw)
target_include_directories(overloadedEngine PRIVATE "${PROJECT_SOURCE_DIR}/third_party")
target_compile_definitions(overloadedEngine PUBLIC GLFW_INCLUDE_NONE)
if(OVERLOADED_ENABLE_AUDIO)
    target_compile_definitions(overloadedEngine PUBLIC OVERLOADED_AUDIO=1)
    target_link_libraries(overloadedEngine PRIVATE miniaudio)
endif()
overloadedLinkPlatformLibraries(overloadedEngine)
overloadedEnableWarnings(overloadedEngine)

# ---------------------------------------------------------------- executable
add_executable(overloaded main.cpp)
target_link_libraries(overloaded PRIVATE overloadedEngine)
overloadedEnableWarnings(overloaded)

add_custom_command(TARGET overloaded POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${PROJECT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:overloaded>/assets"
    COMMENT "Copying assets next to the executable")
