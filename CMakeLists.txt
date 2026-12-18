cmake_minimum_required(VERSION 3.16)
project(3D_Bounce_Neon_Run VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_executable(3d_bounce
    src/main.cpp
    src/vec3f.cpp
    src/game.cpp
    src/drawing.cpp
    src/loadBMP.cpp
    src/audio.cpp
)

target_include_directories(3d_bounce PRIVATE include)
target_link_libraries(3d_bounce PRIVATE OpenGL::GL GLEW::GLEW glfw)
target_compile_options(3d_bounce PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

# SDL2_mixer is optional. The game remains fully playable without audio.
option(BOUNCE_ENABLE_AUDIO "Enable optional SDL2_mixer jump sound" ON)
if(BOUNCE_ENABLE_AUDIO)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SDL2_MIXER QUIET IMPORTED_TARGET SDL2_mixer)
        if(TARGET PkgConfig::SDL2_MIXER)
            target_compile_definitions(3d_bounce PRIVATE BOUNCE_WITH_SDL_MIXER=1)
            target_link_libraries(3d_bounce PRIVATE PkgConfig::SDL2_MIXER)
            message(STATUS "SDL2_mixer found: optional jump audio enabled")
        else()
            message(STATUS "SDL2_mixer not found: building without audio")
        endif()
    else()
        message(STATUS "PkgConfig not found: building without audio")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(game_smoke_test
        tests/game_smoke.cpp
        src/game.cpp
        src/vec3f.cpp
    )
    target_include_directories(game_smoke_test PRIVATE include)
    add_test(NAME game_smoke_test COMMAND game_smoke_test)
endif()
