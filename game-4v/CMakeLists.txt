cmake_minimum_required(VERSION 3.10)
project(FuturesCountdown)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SDL2
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)

# Add executable
add_executable(futures_game
    main.cpp
    game.cpp
    game.h
)

# Link libraries
target_link_libraries(futures_game
    ${SDL2_LIBRARIES}
    ${SDL2_TTF_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
)

# Include directories
target_include_directories(futures_game PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_TTF_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
)

# Set compiler warnings
if(MSVC)
    target_compile_options(futures_game PRIVATE /W4)
else()
    target_compile_options(futures_game PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Set output directory
set_target_properties(futures_game PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Create data directory
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/bin/data)

# Copy resources (if they exist)
if(EXISTS "${CMAKE_SOURCE_DIR}/data")
    add_custom_command(TARGET futures_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:futures_game>/data
    )
endif()

# Print build information
message(STATUS "Building Futures Countdown Game...")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "SDL2-based futuristic game with advanced features")