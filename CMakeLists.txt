cmake_minimum_required(VERSION 3.21)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION"
     SAO2X_VERSION
     LIMIT_COUNT 1)

if(NOT SAO2X_VERSION)
    message(FATAL_ERROR "VERSION file is missing or empty.")
endif()

project(Sao2X
    VERSION ${SAO2X_VERSION}
    DESCRIPTION "Sao-2X Game Engine"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)
include(FetchContent)

# --------------------------------------------------
# Audio Dependency: miniaudio
# --------------------------------------------------

FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG 0.11.26
)

FetchContent_GetProperties(miniaudio)

if(NOT miniaudio_POPULATED)
    FetchContent_Populate(miniaudio)
endif()

find_package(Threads REQUIRED)

# --------------------------------------------------
# Engine Sources
# --------------------------------------------------

set(SAO2X_SOURCES
    engine/src/engine.cpp
    engine/src/config.cpp
    engine/src/logger.cpp
    engine/src/application.cpp

    engine/src/platform.cpp
    engine/src/platform_info.cpp
    engine/src/filesystem.cpp

    engine/src/memory/memory_manager.cpp
    engine/src/resources/resource.cpp

    engine/src/window.cpp
    engine/src/display.cpp

    engine/src/rendering/texture.cpp
    engine/src/rendering/renderer2d.cpp
    engine/src/rendering/model.cpp
    engine/src/rendering/renderer3d.cpp

    engine/src/rendering/graphics_device.cpp
    engine/src/rendering/shader.cpp
    engine/src/rendering/shader_program.cpp

    # Milestone 08: Input System
    engine/src/input/input_manager.cpp

    # Milestone 09: Audio System
    engine/src/audio/audio_clip.cpp
    engine/src/audio/audio_channel.cpp
    engine/src/audio/audio_manager.cpp
    engine/src/audio/miniaudio_impl.cpp
    
    # Milestone 10: Scene & Object System
    engine/src/scene/component.cpp
    engine/src/scene/game_object.cpp
    engine/src/scene/scene.cpp
    engine/src/scene/scene_manager.cpp

    # Milestone 11: Physics & Collision
    engine/src/physics/physics_body.cpp
    engine/src/physics/physics_manager.cpp

    # Milestone 12: Animation System
    engine/src/animation/animation.cpp

    # Milestone 13: UI System
    engine/src/ui/ui.cpp

    engine/src/assets/asset_pipeline.cpp
)

# --------------------------------------------------
# Platform Window Backend
# --------------------------------------------------

if(WIN32)
    list(APPEND SAO2X_SOURCES
        engine/src/platform/windows/window_win32.cpp

        # Milestone 07B: OpenGL Backend
        engine/src/rendering/opengl_backend.cpp
        engine/src/rendering/opengl_renderer3d.cpp
    )
else()
    list(APPEND SAO2X_SOURCES
        engine/src/platform/unsupported/window_unsupported.cpp
    )
endif()

# --------------------------------------------------
# Engine Library
# --------------------------------------------------

add_library(sao2x ${SAO2X_SOURCES})

add_library(Sao2X::Engine ALIAS sao2x)

target_include_directories(sao2x
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/engine/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>

    PRIVATE
        "${miniaudio_SOURCE_DIR}"
)

target_compile_definitions(sao2x
    PUBLIC
        SAO2X_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(sao2x PRIVATE
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(UNIX AND NOT APPLE)
    target_link_libraries(sao2x PRIVATE m)
endif()

# Windows API dependencies
if(WIN32)
    target_link_libraries(sao2x PRIVATE
        user32
        gdi32
        opengl32
    )
endif()

# --------------------------------------------------
# Main Application
# --------------------------------------------------

add_executable(sao2x_app
    engine/src/main.cpp
)

target_compile_definitions(sao2x PRIVATE
    SAO2X_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets"
)

set_target_properties(sao2x_app PROPERTIES
    OUTPUT_NAME "sao2x"
)

target_link_libraries(sao2x_app PRIVATE Sao2X::Engine)

if(MINGW)
    target_link_options(sao2x_app PRIVATE
        -static
        -static-libgcc
        -static-libstdc++
    )
endif()

# --------------------------------------------------
# Tests
# --------------------------------------------------

if(BUILD_TESTING)
    add_executable(sao2x_tests
        tests/smoke_test.cpp
    )

    target_link_libraries(sao2x_tests PRIVATE Sao2X::Engine)

    if(MINGW)
        target_link_options(sao2x_tests PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
        )
    endif()

    add_test(
        NAME Sao2X.CoreTests
        COMMAND sao2x_tests
    )
endif()

# --------------------------------------------------
# Installation
# --------------------------------------------------

install(
    TARGETS sao2x sao2x_app
    EXPORT Sao2XTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
    DIRECTORY engine/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
