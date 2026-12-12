cmake_minimum_required(VERSION 3.11)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)

project(levikno)

include(FindPkgConfig)


# options
option(LVN_BUILD_EXAMPLES "Build example programs" ON)
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(LVN_BUILD_WAYLAND "Build support for wayland" ON)
option(LVN_BUILD_X11 "Build support for x11" ON)
option(LVN_BUILD_WIN32 "Build support for win32 api" ON)
option(LVN_BUILD_OPENGL "Build support for opengl" ON)
option(LVN_BUILD_VULKAN "Build support for vulkan" ON)
option(LVN_BUILD_GLSLANG "Build support for glslang" ON)
option(LVN_BUILD_MINIAUDIO "Build support for miniaudio" ON)

option(LVN_STATIC_LINK_GLSLANG "Statically link glslang library" OFF)

set(LVN_LIB_TYPE "${LVN_LIB_TYPE}" CACHE STRING
    "Library type override for levikno (SHARED, STATIC, OBJECT, or empty to follow BUILD_SHARED_LIBS)")

# output dirs
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# platform
if (WIN32)
    add_definitions(-DLVN_PLATFORM_WINDOWS)
    add_definitions(-DLVN_INCLUDE_WIN32)
elseif(APPLE)
    add_definitions(-DLVN_PLATFORM_MACOS)
elseif(UNIX AND NOT APPLE)
    add_definitions(-DLVN_PLATFORM_LINUX)
    add_definitions(-DLVN_PLATFORM_UNUX)
else()
    add_definitions(-DLVN_PLATFORM_UNKNOWN)
endif()

# compiler options
if (MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wpedantic -Wvla)
endif()

# window support

# wayland
if (LVN_BUILD_WAYLAND)
    pkg_check_modules(Wayland QUIET
        wayland-client>=0.2.7
        wayland-cursor>=0.2.7
        wayland-egl>=0.2.7
        xkbcommon>=0.5.0)

    if (Wayland_FOUND)
        message("wayland found, including wayland support")
        add_definitions(-DLVN_INCLUDE_WAYLAND)
    endif()
endif()

# x11
if (LVN_BUILD_X11)
    find_package(X11)

    if (X11_FOUND)
        message("X11 found, including X11 support")
        add_definitions(-DLVN_INCLUDE_X11)
    endif()
endif()


# core
set(LVN_SRC
    include/levikno/levikno.h
    src/levikno.c
    src/levikno_internal.h
    src/lvn_cma.h
    src/lvn_platform.c
)

add_library(levikno ${LVN_LIB_TYPE} ${LVN_SRC})

target_include_directories(levikno
    PRIVATE
        include/levikno
        src/external
        src
)

# graphics
set(LVN_GRAPHICS_SRC
    include/levikno/lvn_graphics.h
    src/lvn_graphics.c
    src/lvn_graphics_internal.h
    src/lvn_platform.c
    src/external/stb_image.h
)

set(LVN_GRAPHICS_LIBS)

# opengl
if (LVN_BUILD_OPENGL)
    find_package(OpenGL)

    if (OpenGL_FOUND)
        message("OpenGL found, including OpenGL support")
        add_definitions(-DLVN_INCLUDE_OPENGL)

        list(APPEND LVN_GRAPHICS_SRC
            src/external/KHR/khrplatform.h
            src/api/lvn_impl_ogl.c
            src/api/lvn_impl_ogl.h
        )

        if (OpenGL_EGL_FOUND)
            message("EGL found, including EGL support")
            add_definitions(-DLVN_INCLUDE_EGL)

            list(APPEND LVN_GRAPHICS_SRC
                src/api/lvn_impl_egl_loader.c
                src/api/lvn_impl_egl_loader.h
            )
        endif()
    endif()
endif()

# vulkanSDK
if (LVN_BUILD_VULKAN)
    set(MIN_VULKAN_VERSION 1.3)
    find_package(Vulkan ${MIN_VULKAN_VERSION})

    if (Vulkan_FOUND)
        message("Vulkan SDK found, including vulkan support")
        add_definitions(-DLVN_INCLUDE_VULKAN)
        list(APPEND LVN_GRAPHICS_SRC
            src/api/lvn_impl_vk.c
            src/api/lvn_impl_vk.h
            src/api/lvn_impl_vk_backends.h
            src/external/vk_mem_alloc.cpp
            src/external/vk_mem_alloc.h
        )
    else()
        message("cannot find Vulkan SDK, skipping vulkan support")
    endif()
endif()

# glslang
if (LVN_BUILD_GLSLANG)
    find_package(glslang CONFIG)

    if (TARGET glslang::glslang AND TARGET glslang::SPIRV)
        message("glslang and SPIRV found, including glslang support")
        add_definitions(-DLVN_INCLUDE_GLSLANG)
        list(APPEND LVN_GRAPHICS_SRC
            src/api/lvn_impl_glslang.c
            src/api/lvn_impl_glslang.h
        )
        if (LVN_STATIC_LINK_GLSLANG)
            message("glslang static linking enabled, glslang will be statically linked to the graphics library")
            add_definitions(-DLVN_GLSLANG_STATIC_LINKING)
            list(APPEND LVN_GRAPHICS_LIBS
                glslang::glslang
                glslang::SPIRV
            )
        endif()
    else()
        # NOTE: add compiling from source
        add_definitions(-DLVN_GLSLANG_STATIC_LINKING)
    endif()
endif()

add_library(lvngraphics ${LVN_LIB_TYPE} ${LVN_GRAPHICS_SRC})

target_include_directories(lvngraphics
    PRIVATE
        include/levikno
        src/api
        src
        src/external
        src/external/vulkan/include
)

# build definitions
target_compile_definitions(lvngraphics PRIVATE
    $<$<CONFIG:Debug>:LVN_CONFIG_DEBUG>
    $<$<CONFIG:Release>:LVN_CONFIG_RELEASE>
)

# statically linked libraries
target_link_libraries(lvngraphics
    PRIVATE
        ${LVN_GRAPHICS_LIBS}
)

# audio
if(LVN_BUILD_MINIAUDIO)
    add_definitions(-DLVN_INCLUDE_MINIAUDIO)
    message("including miniaudio support")
endif()

set(LVN_AUDIO_SRC
    include/levikno/lvn_audio.h
    src/lvn_audio.c
    src/lvn_audio_internal.h
)

add_library(lvnaudio ${LVN_LIB_TYPE} ${LVN_AUDIO_SRC})

target_include_directories(lvnaudio
    PRIVATE
        include/levikno
        src/api
        src
        src/external
)

# build definitions
target_compile_definitions(lvnaudio PRIVATE
    $<$<CONFIG:Debug>:LVN_CONFIG_DEBUG>
    $<$<CONFIG:Release>:LVN_CONFIG_RELEASE>
)

# build examples
if(LVN_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
