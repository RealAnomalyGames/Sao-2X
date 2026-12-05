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


# Lua 5.4.8
FetchContent_Declare(
    lua
    URL https://www.lua.org/ftp/lua-5.4.8.tar.gz
)

FetchContent_GetProperties(lua)

if(NOT lua_POPULATED)
    FetchContent_Populate(lua)
endif()

set(SAO2X_LUA_SOURCES
    ${lua_SOURCE_DIR}/src/lapi.c
    ${lua_SOURCE_DIR}/src/lcode.c
    ${lua_SOURCE_DIR}/src/lctype.c
    ${lua_SOURCE_DIR}/src/ldebug.c
    ${lua_SOURCE_DIR}/src/ldo.c
    ${lua_SOURCE_DIR}/src/ldump.c
    ${lua_SOURCE_DIR}/src/lfunc.c
    ${lua_SOURCE_DIR}/src/lgc.c
    ${lua_SOURCE_DIR}/src/llex.c
    ${lua_SOURCE_DIR}/src/lmem.c
    ${lua_SOURCE_DIR}/src/lobject.c
    ${lua_SOURCE_DIR}/src/lopcodes.c
    ${lua_SOURCE_DIR}/src/lparser.c
    ${lua_SOURCE_DIR}/src/lstate.c
    ${lua_SOURCE_DIR}/src/lstring.c
    ${lua_SOURCE_DIR}/src/ltable.c
    ${lua_SOURCE_DIR}/src/ltm.c
    ${lua_SOURCE_DIR}/src/lundump.c
    ${lua_SOURCE_DIR}/src/lvm.c
    ${lua_SOURCE_DIR}/src/lzio.c

    ${lua_SOURCE_DIR}/src/lauxlib.c
    ${lua_SOURCE_DIR}/src/lbaselib.c
    ${lua_SOURCE_DIR}/src/lcorolib.c
    ${lua_SOURCE_DIR}/src/ldblib.c
    ${lua_SOURCE_DIR}/src/liolib.c
    ${lua_SOURCE_DIR}/src/lmathlib.c
    ${lua_SOURCE_DIR}/src/loadlib.c
    ${lua_SOURCE_DIR}/src/loslib.c
    ${lua_SOURCE_DIR}/src/lstrlib.c
    ${lua_SOURCE_DIR}/src/ltablib.c
    ${lua_SOURCE_DIR}/src/lutf8lib.c
    ${lua_SOURCE_DIR}/src/linit.c
)

add_library(sao2x_lua STATIC ${SAO2X_LUA_SOURCES})

target_include_directories(sao2x_lua
    PUBLIC
        ${lua_SOURCE_DIR}/src
)

set_target_properties(sao2x_lua PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

if(WIN32)
    target_compile_definitions(sao2x_lua PRIVATE LUA_USE_WINDOWS)
elseif(UNIX AND NOT APPLE)
    target_compile_definitions(sao2x_lua PRIVATE LUA_USE_LINUX)
    target_link_libraries(sao2x_lua PUBLIC
        ${CMAKE_DL_LIBS}
        m
    )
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

    engine/src/scripting/script_runtime.cpp
    engine/src/scripting/script_component.cpp
    engine/src/scripting/scene_script.cpp
    engine/src/scripting/native_script.cpp
    engine/src/scripting/prefab.cpp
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

target_link_libraries(sao2x PRIVATE
    sao2x_lua
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

# ---------------------------------------------------------
# Sao-2X Editor
# ---------------------------------------------------------

set(SAO2X_EDITOR_SOURCES
    editor/src/main.cpp
    editor/src/editor_application.cpp
    editor/src/editor_layout.cpp
    editor/src/scene_hierarchy.cpp
    editor/src/inspector.cpp
    editor/src/asset_browser.cpp
    editor/src/scene_viewport.cpp
)

add_executable(sao2x_editor
    ${SAO2X_EDITOR_SOURCES}
)

target_include_directories(sao2x_editor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/editor/include
)

target_link_libraries(sao2x_editor
    PRIVATE
        Sao2X::Engine
)

target_compile_features(sao2x_editor
    PRIVATE
        cxx_std_17
)

set_target_properties(sao2x_editor PROPERTIES
    OUTPUT_NAME "Sao2XEditor"
)

if(MINGW)
    target_link_options(sao2x_editor PRIVATE
        -static
        -static-libgcc
        -static-libstdc++
    )
endif()

if(WIN32)
    target_link_libraries(sao2x_editor
        PRIVATE
            user32
            gdi32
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

install(TARGETS sao2x sao2x_app
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# The editor executable is installed at the package root.
install(TARGETS sao2x_editor
    RUNTIME DESTINATION .
)

install(DIRECTORY engine/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
