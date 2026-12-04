# raylib 6.2 is an external dependency and is not part of the repository.
# Point RAYLIB_DIR at the folder that holds raylib.h and raylib.lib, e.g.
#   cmake -B build -DRAYLIB_DIR=D:/libs/raylib/src
set(RAYLIB_DIR "C:/raylib/raylib/src" CACHE PATH "Folder containing raylib.h and raylib.lib (raylib 6.2)")

find_path(RAYLIB_INCLUDE_DIR raylib.h HINTS ${RAYLIB_DIR} NO_DEFAULT_PATH)
find_library(RAYLIB_LIBRARY NAMES raylib HINTS ${RAYLIB_DIR} NO_DEFAULT_PATH)

if(NOT RAYLIB_INCLUDE_DIR OR NOT RAYLIB_LIBRARY)
    message(FATAL_ERROR
        "raylib 6.2 was not found in RAYLIB_DIR='${RAYLIB_DIR}'.\n"
        "Install it there or configure with -DRAYLIB_DIR=<folder with raylib.h and raylib.lib>.")
endif()

file(GLOB_RECURSE GAMEUI_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
file(GLOB_RECURSE GAMEUI_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/inc/*.h)

add_executable(GameUI ${GAMEUI_SOURCES} ${GAMEUI_HEADERS})

target_include_directories(GameUI PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
    ${RAYLIB_INCLUDE_DIR}
)

target_compile_definitions(GameUI PRIVATE
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
    _CONSOLE
)

target_link_libraries(GameUI PRIVATE
    project_options
    GameLogic
    ${RAYLIB_LIBRARY}
    winmm
    gdi32
)

# raylib.lib is built against the release CRT (MSVCRT); Debug uses MSVCRTD, so drop the
# release one to avoid mixing runtimes (LNK4098).
if(MSVC)
    target_link_options(GameUI PRIVATE $<$<CONFIG:Debug>:/NODEFAULTLIB:MSVCRT>)
endif()

# The game loads Assets/... relative to the working directory: copy them next to the exe
# and start the Visual Studio debugger there.
add_custom_command(TARGET GameUI POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${PROJECT_SOURCE_DIR}/Assets
            $<TARGET_FILE_DIR:GameUI>/Assets
    COMMENT "Copying Assets next to GameUI"
)

set_target_properties(GameUI PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:GameUI>
)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${GAMEUI_SOURCES} ${GAMEUI_HEADERS})
