cmake_minimum_required(VERSION 3.16)
project(three_diagonaly LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System Audio)

set(GAME_ASSETS
    assets/backgrounds/menu.jpg
    assets/backgrounds/level_1.jpg
    assets/backgrounds/level_2.jpg
    assets/backgrounds/level_3.jpg
    assets/backgrounds/level_4.jpg
    assets/backgrounds/level_5.jpg
    assets/bonuses/bomb.png
    assets/bonuses/brush.png
    assets/bonuses/chest_closed.png
    assets/bonuses/chest_open.png
    assets/sounds/chest_open.wav
    assets/sounds/chest_found.wav
    assets/sounds/bomb_explosion.wav
    assets/sounds/hammer.wav
    assets/sounds/brush.wav
    assets/sounds/button_click.wav
    assets/sounds/tile_bonus_click.wav
    assets/sounds/tile_fall.wav
    assets/sounds/bonus_merge.wav
    assets/sounds/victory_melody.wav
    assets/sounds/defeat_melody.wav
    assets/music/menu_theme.mp3
    assets/music/level_1.mp3
    assets/music/level_5.mp3
    assets/music/level_4.mp3
    assets/music/level_3.mp3
    assets/music/level_2.mp3
    assets/bonuses/hammer.png
    assets/gems/amethyst_circle.png
    assets/gems/emerald_triangle.png
    assets/gems/ruby_heart.png
    assets/gems/sapphire_square.png
    assets/gems/topaz_diamond.png
)
set(embedded_assets "${CMAKE_CURRENT_BINARY_DIR}/EmbeddedAssets.cpp")
set(embed_script "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedAssets.cmake")
add_custom_command(
    OUTPUT "${embedded_assets}"
    COMMAND "${CMAKE_COMMAND}" "-DASSET_FILES=${GAME_ASSETS}"
            "-DOUTPUT_FILE=${embedded_assets}" -P "${embed_script}"
    DEPENDS ${GAME_ASSETS} "${embed_script}" "${CMAKE_CURRENT_LIST_FILE}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    VERBATIM
)

add_executable(three_diagonaly
    interface.cpp
    GameLogic.cpp
    "${embedded_assets}"
)

target_include_directories(three_diagonaly PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(three_diagonaly
    PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
        SFML::Audio
)

include(CheckPIESupported)
check_pie_supported(LANGUAGES CXX)
if(CMAKE_CXX_LINK_PIE_SUPPORTED)
    set_property(TARGET three_diagonaly PROPERTY POSITION_INDEPENDENT_CODE TRUE)
endif()

if(MSVC)
    target_compile_options(three_diagonaly PRIVATE /GS)
    target_link_options(three_diagonaly PRIVATE /DYNAMICBASE /NXCOMPAT)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(three_diagonaly PRIVATE -fstack-protector-strong)
    target_compile_definitions(three_diagonaly PRIVATE
        "$<$<CONFIG:Release>:_FORTIFY_SOURCE=2>")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_options(three_diagonaly PRIVATE "LINKER:-z,relro,-z,now,-z,noexecstack")
    endif()
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    option(GAME_MACOS_HARDENED_RUNTIME "Sign the macOS executable with Hardened Runtime" ON)
    if(GAME_MACOS_HARDENED_RUNTIME)
        set(signing_args --force --sign - --options runtime --timestamp=none)
        get_target_property(sfml_library_type SFML::Graphics TYPE)
        if(sfml_library_type STREQUAL "SHARED_LIBRARY")
            # Homebrew's shared libraries do not share the game's signing identity.
            set(sfml_entitlements "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SharedSFML.entitlements")
            list(APPEND signing_args --entitlements "${sfml_entitlements}")
            set_property(TARGET three_diagonaly APPEND PROPERTY LINK_DEPENDS "${sfml_entitlements}")
        endif()
        add_custom_command(TARGET three_diagonaly POST_BUILD
            COMMAND /usr/bin/codesign ${signing_args} "$<TARGET_FILE:three_diagonaly>"
            VERBATIM
        )
    endif()
endif()
