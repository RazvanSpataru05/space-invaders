include(FetchContent)

# GoogleTest + GoogleMock are downloaded at configure time: no NuGet packages needed.
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/releases/download/v1.17.0/googletest-1.17.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# Use the same (DLL) C runtime as the rest of the project.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES FOLDER "External/GoogleTest")

file(GLOB UNITTESTS_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB UNITTESTS_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.h)

add_executable(UnitTests ${UNITTESTS_SOURCES} ${UNITTESTS_HEADERS})

source_group("StructTests" FILES
    ActivePowerUpTests.cpp BossStateTests.cpp BoundsProjectileTests.cpp BoundsTests.cpp
    GameEntitiesTests.cpp GameProgressTests.cpp PlayerStateTests.cpp PowerUpPickupTests.cpp
    ProjectileStateTests.cpp UFOStateTests.cpp Vector2Tests.cpp WallStateTests.cpp)

source_group("UtilsTests\\Enemy" FILES
    EnemyCheckEdgeTests.cpp EnemyHealthTests.cpp EnemyMovementTests.cpp EnemyStateTests.cpp
    GetUniformEnemyDistributionTests.cpp)

source_group("UtilsTests\\Projectile" FILES ProjectileUtilsTests.cpp)

source_group("UtilsTests\\Wall" FILES IsValidIndexTests.cpp WallUtilsTests.cpp)

source_group("GameServiceTests" FILES
    GameServiceFixture.h LevelFilesFixture.h GameConfigFactoryTests.cpp
    GameServiceBossTests.cpp GameServiceEnemyTests.cpp GameServiceFactoryTests.cpp
    GameServiceFlowTests.cpp GameServiceLevelTests.cpp GameServiceMovementTests.cpp
    GameServiceObserverTests.cpp GameServicePlayerHitTests.cpp GameServicePowerUpTests.cpp
    GameServiceShootTests.cpp GameServiceUfoTests.cpp GameServiceWallTests.cpp)

target_include_directories(UnitTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_compile_definitions(UnitTests PRIVATE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
    _CONSOLE
)

# main.cpp provides its own main() (InitGoogleMock), so link gmock, not gmock_main.
target_link_libraries(UnitTests PRIVATE
    project_options
    GameLogic
    GTest::gmock
    GTest::gtest
)

include(GoogleTest)
gtest_discover_tests(UnitTests DISCOVERY_MODE PRE_TEST)
