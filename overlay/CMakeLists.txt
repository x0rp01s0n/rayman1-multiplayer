cmake_minimum_required(VERSION 3.16)
project(rayman1_coop LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(rayverse
    src/rayverse.c
    src/stb_vorbis.c
    src/coop_net.c
    src/coop_proto.c
    src/coopnet/coopnet_socket.c
    src/coopnet/coopnet_proto.c
    src/coopnet/coopnet_client.c
    src/coopnet/coopnet_discovery.c
    src/coopnet/coopnet_ed25519.c
    src/coopnet/coopnet_dht.c
)
target_include_directories(rayverse PRIVATE src src/coopnet)

set(COOPNET_MOD_GAME_ID "" CACHE STRING "Override coop-forwarder game_id")
set(COOPNET_MOD_DISCOVERY_URL "" CACHE STRING "Override coop-forwarder discovery URL")
set(COOPNET_MOD_DHT_PUBKEY_HEX "" CACHE STRING "Override coop-forwarder DHT Ed25519 pubkey hex")
set(COOPNET_MOD_FALLBACK_HOST "" CACHE STRING "Override coop-forwarder fallback host")
set(COOPNET_MOD_FALLBACK_PORT "" CACHE STRING "Override coop-forwarder fallback port")
if (NOT COOPNET_MOD_GAME_ID STREQUAL "")
    target_compile_definitions(rayverse PRIVATE COOPNET_MOD_GAME_ID="${COOPNET_MOD_GAME_ID}")
endif()
if (NOT COOPNET_MOD_DISCOVERY_URL STREQUAL "")
    target_compile_definitions(rayverse PRIVATE COOPNET_MOD_DISCOVERY_URL="${COOPNET_MOD_DISCOVERY_URL}")
endif()
if (NOT COOPNET_MOD_DHT_PUBKEY_HEX STREQUAL "")
    target_compile_definitions(rayverse PRIVATE COOPNET_MOD_DHT_PUBKEY_HEX="${COOPNET_MOD_DHT_PUBKEY_HEX}")
endif()
if (NOT COOPNET_MOD_FALLBACK_HOST STREQUAL "")
    target_compile_definitions(rayverse PRIVATE COOPNET_MOD_FALLBACK_HOST="${COOPNET_MOD_FALLBACK_HOST}")
endif()
if (NOT COOPNET_MOD_FALLBACK_PORT STREQUAL "")
    target_compile_definitions(rayverse PRIVATE COOPNET_MOD_FALLBACK_PORT=${COOPNET_MOD_FALLBACK_PORT})
endif()

if (WIN32)
    target_link_libraries(rayverse PRIVATE user32 gdi32 shell32 winmm opengl32 glu32 ws2_32 winhttp)
    # GUI app: no console window next to the game
    set_target_properties(rayverse PROPERTIES WIN32_EXECUTABLE TRUE)
    if (MSVC)
        target_compile_options(rayverse PRIVATE /utf-8 /D_CRT_SECURE_NO_WARNINGS /D_WINSOCK_DEPRECATED_NO_WARNINGS)
        target_link_options(rayverse PRIVATE "$<$<NOT:$<CONFIG:Debug>>:/OPT:REF>" "$<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>" /ENTRY:mainCRTStartup)
    else()
        target_link_libraries(rayverse PRIVATE m)
        target_compile_options(rayverse PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(rayverse PRIVATE -Wl,--gc-sections -static)
    endif()
else()
    find_package(SDL2 CONFIG QUIET)
    if (NOT SDL2_FOUND)
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    endif()
    if (TARGET SDL2::SDL2)
        target_link_libraries(rayverse PRIVATE SDL2::SDL2)
    elseif (TARGET SDL2::SDL2-static)
        target_link_libraries(rayverse PRIVATE SDL2::SDL2-static)
    else()
        target_link_libraries(rayverse PRIVATE PkgConfig::SDL2)
    endif()
    find_package(OpenGL REQUIRED)
    target_link_libraries(rayverse PRIVATE m OpenGL::GL)
    target_compile_options(rayverse PRIVATE -ffunction-sections -fdata-sections)
    if (APPLE)
        target_compile_options(rayverse PRIVATE -DGL_SILENCE_DEPRECATION)
        target_link_options(rayverse PRIVATE -Wl,-dead_strip)
    else()
        find_package(GLEW REQUIRED)
        target_link_libraries(rayverse PRIVATE GLEW::GLEW)
        target_link_options(rayverse PRIVATE -Wl,--gc-sections)
    endif()
endif()

# The engine is Rayverse, the program is Rayman 1 Co-op: name the binary after it,
# so docks, task managers and app menus show our name and match it to the shortcut.
set_target_properties(rayverse PROPERTIES
    OUTPUT_NAME rayman1-coop
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/../bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/../bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/../bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/../bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/../bin"
)
