#include <iostream>
#include <chrono>
#include <thread>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include "game.h"

int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return -1;
    }
    
    // Initialize SDL_ttf
    if (TTF_Init() == -1) {
        std::cerr << "SDL_ttf could not initialize! SDL_ttf Error: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return -1;
    }
    
    // Parse command line arguments
    bool fullscreen = false;
    bool miniWindow = false;
    bool editorMode = false;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--fullscreen") {
            fullscreen = true;
        } else if (arg == "--mini") {
            miniWindow = true;
        } else if (arg == "--editor") {
            editorMode = true;
        }
    }
    
    // For now, just print the flags to avoid unused variable warnings
    if (fullscreen) std::cout << "Fullscreen mode enabled" << std::endl;
    if (miniWindow) std::cout << "Mini window mode enabled" << std::endl;
    if (editorMode) std::cout << "Editor mode enabled" << std::endl;
    
    // Create the game
    Game game;
    
    // Initialize the game
    if (!game.init()) {
        std::cerr << "Failed to initialize game" << std::endl;
        TTF_Quit();
        SDL_Quit();
        return -1;
    }
    
    // Run the game
    game.run();
    
    // Cleanup
    game.cleanup();
    
    // Quit SDL
    TTF_Quit();
    SDL_Quit();
    
    return 0;
}