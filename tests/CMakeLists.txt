add_executable(overloadedTests
    TestMain.cpp
    unit/MathTests.cpp
    unit/CollisionTests.cpp
    unit/ObstacleFieldTests.cpp
    unit/GameSessionTests.cpp)
target_include_directories(overloadedTests PRIVATE support)
target_link_libraries(overloadedTests PRIVATE overloadedGame)
overloadedEnableWarnings(overloadedTests)
add_test(NAME overloadedUnitTests COMMAND overloadedTests)
