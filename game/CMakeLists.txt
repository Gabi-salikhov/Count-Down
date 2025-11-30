cmake_minimum_required(VERSION 3.15)
project(FuturesCountdown)

# Set policy for compatibility with older CMake versions
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)
# Find additional packages
find_package(Threads REQUIRED)

# Add nlohmann/json library
find_package(nlohmann_json 3.10.5 REQUIRED)
if(NOT nlohmann_json_FOUND)
    # Fallback to FetchContent if package not found
    include(FetchContent)
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.10.5/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(FETCHCONTENT_QUIET OFF)
    FetchContent_MakeAvailable(json)
endif()
# Set compiler warnings
if(MSVC)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror -Wshadow -Wformat=2 -Wconversion)
endif()
# Set optimization level
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
    add_compile_definitions(DEBUG=1)
else()
    add_compile_options(-O3 -DNDEBUG)
    add_compile_definitions(NDEBUG=1)
endif()
# Source files
set(CORE_SOURCES
    src/core/app.cpp
    src/core/statemanager.cpp
    src/core/uimanager.cpp
    src/core/inputmanager.cpp
    src/core/windowmanager.cpp
    src/core/resourcemanager.cpp
)
set(STATE_SOURCES
    # State implementations will be added when they are created
)
set(UI_SOURCES
    src/ui/uielement.cpp
    src/ui/button.cpp
    src/ui/label.cpp
    src/ui/panel.cpp
    src/ui/hud.cpp
)
set(IO_SOURCES
    src/io/level.cpp
    src/io/persistence.cpp
)
# Add executable
add_executable(futures_game
    main.cpp
    game.cpp
    ${CORE_SOURCES}
    ${STATE_SOURCES}
    ${UI_SOURCES}
    ${IO_SOURCES}
)
# Enable C++17 features
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.8)
    target_compile_features(futures_game PRIVATE cxx_std_17)
endif()
# Set compiler warnings for the target
if(MSVC)
    target_compile_options(futures_game PRIVATE /W4 /WX /permissive- /bigobj)
else()
    target_compile_options(futures_game PRIVATE -Wall -Wextra -Wpedantic -Werror -Wshadow -Wformat=2 -Wconversion)
endif()
# Set optimization level for the target
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(futures_game PRIVATE -g -O0)
else()
    target_compile_options(futures_game PRIVATE -O3 -DNDEBUG)
endif()
# Link libraries
target_link_libraries(futures_game
    ${SDL2_LIBRARIES}
    ${SDL2_TTF_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
    Threads::Threads
    nlohmann_json::nlohmann_json
)
# Include directories
target_include_directories(futures_game PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_TTF_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)
# Set output directory
set_target_properties(futures_game PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
# Create data directory
# Create directories
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/data)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/assets)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/levels)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/saves)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/highscores)
# Copy resources (if they exist)
if(EXISTS "${CMAKE_SOURCE_DIR}/data")
    add_custom_command(TARGET futures_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:futures_game>/data
    )
endif()
# Copy assets (if they exist)
if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    add_custom_command(TARGET futures_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:futures_game>/assets
    )
endif()
# Install rules
install(TARGETS futures_game
    RUNTIME DESTINATION bin
)
# Add compile definitions
target_compile_definitions(futures_game PRIVATE
    $<$<CONFIG:Debug>:DEBUG=1>
    $<$<CONFIG:Release>:NDEBUG=1>
    $<$<PLATFORM_ID:Windows>:_WINDOWS>
    $<$<PLATFORM_ID:Linux>:_LINUX>
    $<$<PLATFORM_ID:Darwin>:_MACOS>
)
# Print build information
message(STATUS "Building Futures Countdown Game...")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "SDL2-based futuristic game with advanced features")
message(STATUS "Architecture: Modular with core/state/engine/ui/editor/gameplay/io modules")
# Add custom targets
add_custom_target(run
    COMMAND ${CMAKE_BINARY_DIR}/bin/futures_game
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    DEPENDS futures_game
)
add_custom_target(run-debug
    COMMAND ${CMAKE_BINARY_DIR}/bin/futures_game --debug
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    DEPENDS futures_game
)
add_custom_target(run-editor
    COMMAND ${CMAKE_BINARY_DIR}/bin/futures_game --editor
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    DEPENDS futures_game
)
add_custom_target(run-fullscreen
    COMMAND ${CMAKE_BINARY_DIR}/bin/futures_game --fullscreen
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    DEPENDS futures_game
)
add_custom_target(run-mini
    COMMAND ${CMAKE_BINARY_DIR}/bin/futures_game --mini
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    DEPENDS futures_game
)
# Code coverage (if available)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_package(Gcov)
    if(Gcov_FOUND)
        target_compile_options(futures_game PRIVATE --coverage)
        target_link_libraries(futures_game gcov)
    endif()
endif()
# Static analysis (if available)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_program(CLANG_TIDY clang-tidy)
    if(CLANG_TIDY)
        add_custom_target(tidy
            COMMAND ${CLANG_TIDY} src/*.cpp -- -std=c++17
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
            USES_TERMINAL
        )
    endif()
endif()