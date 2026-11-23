# Hexen 360: Crispy Doom 7.2's Hexen for the Xbox 360, built with xsdk and SDL-xenon (README.md), as Heretic 360 is.
#
#   cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=$HOME/xsdk/cmake/xsdk.cmake \
#     -DSDL3_DIR=$HOME/SDL-xenon/build-xsdk -DCMAKE_BUILD_TYPE=Release
#   cmake --build build
#
# That makes build/hexen.xex.
cmake_minimum_required(VERSION 3.25)
project(hexen360 C)

find_package(SDL3 CONFIG REQUIRED)

# Crispy Doom's sources, as released but for a few lines (README.md, "What changed in Crispy Doom's code").
file(GLOB CRISPY_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
file(GLOB HEXEN_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/hexen/*.c")
# h2_main.c includes hexen_icon.c itself.
list(FILTER HEXEN_SOURCES EXCLUDE REGEX "hexen_icon\\.c$")
# Crispy Doom's OPL library: the music player's chip (Nuked OPL3) and its timing; opl_sdl.c's place is taken by
# xenon/opl_xsdk.c.
file(GLOB OPL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/opl/*.c")
# The Xbox 360's side: video, controller, sound, timer, system, and stubs for what's left out.
file(GLOB PORT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/xenon/*.c")

add_executable(hexen ${PORT_SOURCES} ${CRISPY_SOURCES} ${HEXEN_SOURCES} ${OPL_SOURCES})
set_target_properties(hexen PROPERTIES C_STANDARD 17 C_EXTENSIONS ON)
# xenon/ first: its headers replace Crispy Doom's SDL2 ones (i_swap.h, i_input.h, i_joystick.h, the textscreen
# headers) and give config.h.
target_include_directories(hexen PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/xenon"
	"${CMAKE_CURRENT_SOURCE_DIR}/src"
	"${CMAKE_CURRENT_SOURCE_DIR}/opl")
target_compile_definitions(hexen PRIVATE HEXEN360)
# Crispy Doom's own code builds with warnings on PowerPC; they're shown, not fatal.
target_compile_options(hexen PRIVATE -Wall -Wno-unused-parameter -fno-strict-aliasing)
target_link_libraries(hexen PRIVATE SDL3::SDL3-static)

# Writes hexen_shaders.h, with blit_vert and blit_frag.
xsdk_add_shaders(hexen xenon/blit.vert xenon/blit.frag)
# A title ID of its own ("HX36"; Heretic 360's is "H360"), not the one every xsdk title without one shares, and the
# name Aurora and the dashboard show.
xsdk_add_xex(hexen TITLE_ID 0x48583336 NAME "Hexen" VERSION 0.1.0.0)
