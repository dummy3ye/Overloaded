add_executable(overloadedTests
    TestMain.cpp
    unit/MathTests.cpp
    unit/CollisionTests.cpp
    unit/ObstacleFieldTests.cpp
    unit/GameSessionTests.cpp
    unit/RotorCatalogTests.cpp
    unit/RotorTransformTests.cpp
    unit/SettingsTests.cpp
    # Compile Settings without linking the GL-heavy engine library.
    ${PROJECT_SOURCE_DIR}/src/core/Settings.cpp)
target_include_directories(overloadedTests PRIVATE support
    ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(overloadedTests PRIVATE overloadedGame)
overloadedEnableWarnings(overloadedTests)
add_test(NAME overloadedUnitTests COMMAND overloadedTests)
