cmake_minimum_required(VERSION 3.16)
project(ARPEGGI LANGUAGES C)

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)
find_package(glfw3 3.3 CONFIG QUIET)

if(NOT TARGET glfw)
    if(UNIX AND NOT APPLE)
        find_package(X11 QUIET)
        if(NOT (X11_FOUND AND X11_Xrandr_INCLUDE_PATH AND X11_Xinerama_INCLUDE_PATH
            AND X11_Xcursor_INCLUDE_PATH AND X11_Xi_INCLUDE_PATH))
            message(FATAL_ERROR
                "GLFW development files and the X11 headers for building GLFW are missing.\n"
                "  Fedora: sudo dnf install glfw-devel\n"
                "  Debian/Ubuntu: sudo apt install libglfw3-dev\n"
                "See README.md for source-build prerequisites.")
        endif()
    endif()
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples")
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests")
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW docs")
    set(GLFW_INSTALL OFF CACHE BOOL "Install GLFW")
    FetchContent_Declare(glfw
        URL https://codeload.github.com/glfw/glfw/tar.gz/refs/tags/3.3.8
        URL_HASH SHA256=f30f42e05f11e5fc62483e513b0488d5bceeab7d9c5da0ffe2252ad81816c713
    )
    FetchContent_MakeAvailable(glfw)
endif()

add_subdirectory(MLX42 EXCLUDE_FROM_ALL)

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS srcs/*.c)
file(GLOB LIBFT_SOURCES CONFIGURE_DEPENDS lib/libft/ft_*.c)
list(FILTER LIBFT_SOURCES EXCLUDE REGEX "_bonus[.]c$")
add_library(arpeggi_libft STATIC ${LIBFT_SOURCES})
target_compile_options(arpeggi_libft PRIVATE -Wall -Wextra -Werror)
add_executable(cub3D
    ${GAME_SOURCES}
    lib/gnl/srcs/get_next_line.c lib/gnl/srcs/get_next_line_utils.c
)
target_include_directories(cub3D PRIVATE . lib/gnl/srcs)
target_compile_options(cub3D PRIVATE -Wall -Wextra -Werror)
set_target_properties(cub3D PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES)
set(ARPEGGI_SOURCES ${GAME_SOURCES})
list(FILTER ARPEGGI_SOURCES INCLUDE REGEX "/arpeggi_[^/]*[.]c$")
set_source_files_properties(${ARPEGGI_SOURCES} PROPERTIES COMPILE_OPTIONS "-O2")
target_link_libraries(cub3D PRIVATE mlx42 arpeggi_libft Threads::Threads ${CMAKE_DL_LIBS} m)
