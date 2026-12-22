cmake_minimum_required(VERSION 3.20)
project(SnowGlobeClock_PC C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    u8g2
    GIT_REPOSITORY https://github.com/olikraus/u8g2.git
    GIT_TAG master
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(u8g2)

find_package(SDL2 CONFIG REQUIRED)

file(GLOB U8G2_CORE CONFIGURE_DEPENDS
    "${u8g2_SOURCE_DIR}/csrc/*.c"
)

add_library(u8g2_core STATIC
    ${U8G2_CORE}
    "${u8g2_SOURCE_DIR}/sys/sdl/common/u8x8_d_sdl_128x64.c"
    "${u8g2_SOURCE_DIR}/sys/sdl/common/u8x8_sdl_key.c"
)
target_include_directories(u8g2_core PUBLIC "${u8g2_SOURCE_DIR}/csrc")
target_compile_definitions(u8g2_core PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(u8g2_core PUBLIC SDL2::SDL2)

add_executable(SnowGlobeClock_PC
    src/main.c
    src/platform/pc/pc_input.c
    src/app/UI_app.c
)
target_include_directories(SnowGlobeClock_PC PRIVATE src)
target_compile_definitions(SnowGlobeClock_PC PRIVATE SDL_MAIN_HANDLED)
target_link_libraries(SnowGlobeClock_PC PRIVATE u8g2_core SDL2::SDL2)

if(MSVC)
    target_compile_options(SnowGlobeClock_PC PRIVATE /W4)
else()
    target_compile_options(SnowGlobeClock_PC PRIVATE -Wall -Wextra -Wpedantic)
endif()
