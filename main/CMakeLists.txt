cmake_minimum_required(VERSION 3.16)

project(intercom LANGUAGES C)

# C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

# LVGL configuration
set(LV_BUILD_CONF_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/config/simulation"
    CACHE PATH ""
)

set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "")
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "")
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "")

# LVGL library
add_subdirectory(external/lvgl)
target_link_libraries(lvgl PUBLIC PkgConfig::SDL2)

# Application source files
add_executable(intercom_sim
    src/main.c
    src/ui/screens/home_screen.c
)

# Include directories
target_include_directories(intercom_sim PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# Link libraries
target_link_libraries(intercom_sim PRIVATE
    lvgl
    m
)

# Compiler warnings
target_compile_options(intercom_sim PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)