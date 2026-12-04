file(GLOB_RECURSE GAMELOGIC_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE GAMELOGIC_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/*.hpp
)

add_library(GameLogic STATIC ${GAMELOGIC_SOURCES} ${GAMELOGIC_HEADERS})

# inc/ is the include root for GameLogic itself and for everything that links it.
target_include_directories(GameLogic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/inc)

target_link_libraries(GameLogic PRIVATE project_options)

target_compile_definitions(GameLogic PRIVATE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
    _LIB
)

target_precompile_headers(GameLogic PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/inc/pch.h)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${GAMELOGIC_SOURCES} ${GAMELOGIC_HEADERS})
