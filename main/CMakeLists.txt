cmake_minimum_required(VERSION 3.16)

project(intercom LANGUAGES C)

# C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# -DPLATFORM=rv1106
set(PLATFORM "simulation" CACHE STRING "Target platform")

set_property(CACHE PLATFORM PROPERTY STRINGS
    simulation
    rv1106
)

if(PLATFORM STREQUAL "simulation")

    message(STATUS "Building for Simulation")

    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

    set(PLATFORM_SOURCE
        src/platform/simulation/platform.c
        src/platform/simulation/relay.c
    )

    set(APP_TARGET intercom_sim)

elseif(PLATFORM STREQUAL "rv1106")

    message(STATUS "Building for RV1106")

    set(PLATFORM_SOURCE
        src/platform/rv1106/platform.c
    )

    set(APP_TARGET intercom_rv1106)

else()

    message(FATAL_ERROR "Unknown platform: ${PLATFORM}")

endif()
# LVGL configuration
set(LV_BUILD_CONF_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/config/${PLATFORM}"
    CACHE PATH "" FORCE
)

set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "")
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "")
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "")

# LVGL library
add_subdirectory(external/lvgl)
if(PLATFORM STREQUAL "simulation")
    target_link_libraries(lvgl PUBLIC PkgConfig::SDL2)
endif()

# Application source files
add_executable(${APP_TARGET}
    src/main.c
    src/ui/screens/home_screen.c
    src/app/door.c
    src/app/app.c
    
    ${PLATFORM_SOURCE}
)

# Include directories
target_include_directories(${APP_TARGET} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

# Link libraries
target_link_libraries(${APP_TARGET} PRIVATE
    lvgl
    m
)

# Compiler warnings
target_compile_options(${APP_TARGET} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)