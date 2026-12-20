cmake_minimum_required(VERSION 3.16)
project(rayman1_coop LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(rayverse
    src/rayverse.c
    src/stb_vorbis.c
    src/coop_net.c
    src/coop_proto.c
)
target_include_directories(rayverse PRIVATE src)

if (WIN32)
    target_link_libraries(rayverse PRIVATE user32 gdi32 shell32 winmm opengl32 glu32 ws2_32)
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
