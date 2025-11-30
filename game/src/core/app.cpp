#include "app.h"
#include "statemanager.h"
#include "resourcemanager.h"
#include "uimanager.h"
#include "inputmanager.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include <filesystem>

App::App() 
    : window(nullptr), renderer(nullptr), running(false), fullscreen(false), 
      miniWindow(false), windowWidth(1200), windowHeight(800), dpiScale(1.0f),
      lastFrameTime(0), deltaTime(0.0f), fixedDeltaTime(1.0f/60.0f), accumulator(0.0f) {
    
    // Initialize default settings
    settings.fullscreen = false;
    settings.miniWindow = false;
    settings.windowWidth = 1200;
    settings.windowHeight = 800;
    settings.masterVolume = 1.0f;
    settings.musicVolume = 0.7f;
    settings.sfxVolume = 0.8f;
    settings.vsync = true;
    settings.highContrast = false;
    settings.uiScale = 1.0f;
    settings.playerName = "PLAYER";
}

App::~App() {
    cleanup();
}

bool App::init(int argc, char* argv[]) {
    // Parse command line arguments
    parseCommandLine(argc, argv);
    
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Load settings
    loadSettings();
    applySettings();
    
    // Create window
    Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    
    if (fullscreen) {
        windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }
    
    window = SDL_CreateWindow("Futures Countdown - 2 Days Left",
                             SDL_WINDOWPOS_CENTERED,
                             SDL_WINDOWPOS_CENTERED,
                             static_cast<int>(static_cast<float>(windowWidth) * dpiScale),
                             static_cast<int>(static_cast<float>(windowHeight) * dpiScale),
                             windowFlags);
    
    if (window == nullptr) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Create renderer
    Uint32 rendererFlags = SDL_RENDERER_ACCELERATED;
    if (settings.vsync) {
        rendererFlags |= SDL_RENDERER_PRESENTVSYNC;
    }
    
    renderer = SDL_CreateRenderer(window, -1, rendererFlags);
    if (renderer == nullptr) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Get DPI scaling
    int displayIndex = SDL_GetWindowDisplayIndex(window);
    float ddpi, hdpi, vdpi;
    if (SDL_GetDisplayDPI(displayIndex, &ddpi, &hdpi, &vdpi) == 0) {
        dpiScale = hdpi / 96.0f; // 96 DPI is the reference
    }
    
    // Initialize managers
    resourceManager = std::make_unique<ResourceManager>(renderer);
    inputManager = std::make_unique<InputManager>();
    uiManager = std::make_unique<UIManager>(renderer, resourceManager.get(), inputManager.get());
    gameStateManager = std::make_unique<GameStateManager>(this);
    
    // Initialize managers
    if (!resourceManager->init()) {
        std::cerr << "Failed to initialize resource manager!" << std::endl;
        return false;
    }
    
    if (!inputManager->init()) {
        std::cerr << "Failed to initialize input manager!" << std::endl;
        return false;
    }
    
    if (!uiManager->init()) {
        std::cerr << "Failed to initialize UI manager!" << std::endl;
        return false;
    }
    
    if (!gameStateManager->init()) {
        std::cerr << "Failed to initialize game state manager!" << std::endl;
        return false;
    }
    
    // Initialize timing
    lastFrameTime = SDL_GetTicks();
    
    running = true;
    return true;
}

void App::run() {
    while (running) {
        // Calculate delta time
        Uint32 currentTime = SDL_GetTicks();
        deltaTime = static_cast<float>(currentTime - lastFrameTime) / 1000.0f;
        lastFrameTime = currentTime;
        
        // Cap delta time to prevent spiral of death
        deltaTime = std::min(deltaTime, 0.1f);
        
        // Handle input
        inputManager->handleEvents();
        
        // Update game logic with fixed timestep
        accumulator += deltaTime;
        while (accumulator >= fixedDeltaTime) {
            gameStateManager->update(fixedDeltaTime);
            accumulator -= fixedDeltaTime;
        }
        
        // Render
        gameStateManager->render();
        
        // Target 60 FPS
        Uint32 frameTime = SDL_GetTicks() - currentTime;
        if (frameTime < 16) { // 16ms = ~60 FPS
            SDL_Delay(16 - frameTime);
        }
    }
}

void App::cleanup() {
    if (gameStateManager) {
        gameStateManager->cleanup();
    }
    
    if (uiManager) {
        uiManager->cleanup();
    }
    
    if (inputManager) {
        inputManager->cleanup();
    }
    
    if (resourceManager) {
        resourceManager->cleanup();
    }
    
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    
    SDL_Quit();
}

void App::toggleFullscreen() {
    fullscreen = !fullscreen;
    applySettings();
    saveSettings();
}

void App::toggleMiniWindow() {
    miniWindow = !miniWindow;
    applySettings();
    saveSettings();
}

void App::setWindowSize(int width, int height) {
    windowWidth = width;
    windowHeight = height;
    applySettings();
    saveSettings();
}

void App::centerWindow() {
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

void App::loadSettings() {
    std::string settingsPath = "settings.json";
    std::ifstream file(settingsPath);
    
    if (file.is_open()) {
        // Simple JSON parsing (in a real implementation, use a JSON library)
        std::string line;
        while (std::getline(file, line)) {
            if (line.find("\"fullscreen\":") != std::string::npos) {
                settings.fullscreen = (line.find("true") != std::string::npos);
            } else if (line.find("\"miniWindow\":") != std::string::npos) {
                settings.miniWindow = (line.find("true") != std::string::npos);
            } else if (line.find("\"windowWidth\":") != std::string::npos) {
                settings.windowWidth = std::stoi(line.substr(line.find(":") + 1));
            } else if (line.find("\"windowHeight\":") != std::string::npos) {
                settings.windowHeight = std::stoi(line.substr(line.find(":") + 1));
            } else if (line.find("\"masterVolume\":") != std::string::npos) {
                settings.masterVolume = std::stof(line.substr(line.find(":") + 1));
            } else if (line.find("\"vsync\":") != std::string::npos) {
                settings.vsync = (line.find("true") != std::string::npos);
            } else if (line.find("\"highContrast\":") != std::string::npos) {
                settings.highContrast = (line.find("true") != std::string::npos);
            } else if (line.find("\"uiScale\":") != std::string::npos) {
                settings.uiScale = std::stof(line.substr(line.find(":") + 1));
            } else if (line.find("\"playerName\":") != std::string::npos) {
                settings.playerName = line.substr(line.find(":") + 2, line.find(",") - line.find(":") - 3);
            }
        }
        file.close();
    }
}

void App::saveSettings() {
    std::string settingsPath = "settings.json";
    std::ofstream file(settingsPath);
    
    if (file.is_open()) {
        file << "{\n";
        file << "  \"fullscreen\": " << (fullscreen ? "true" : "false") << ",\n";
        file << "  \"miniWindow\": " << (miniWindow ? "true" : "false") << ",\n";
        file << "  \"windowWidth\": " << windowWidth << ",\n";
        file << "  \"windowHeight\": " << windowHeight << ",\n";
        file << "  \"masterVolume\": " << settings.masterVolume << ",\n";
        file << "  \"musicVolume\": " << settings.musicVolume << ",\n";
        file << "  \"sfxVolume\": " << settings.sfxVolume << ",\n";
        file << "  \"vsync\": " << (settings.vsync ? "true" : "false") << ",\n";
        file << "  \"highContrast\": " << (settings.highContrast ? "true" : "false") << ",\n";
        file << "  \"uiScale\": " << settings.uiScale << ",\n";
        file << "  \"playerName\": \"" << settings.playerName << "\"\n";
        file << "}\n";
        file.close();
    }
}

void App::applySettings() {
    if (!window) return;
    
    Uint32 windowFlags = SDL_GetWindowFlags(window);
    
    // Handle fullscreen toggle
    if (fullscreen && !(windowFlags & SDL_WINDOW_FULLSCREEN_DESKTOP)) {
        SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    } else if (!fullscreen && (windowFlags & SDL_WINDOW_FULLSCREEN_DESKTOP)) {
        SDL_SetWindowFullscreen(window, 0);
    }
    
    // Handle mini window mode
    if (miniWindow && !fullscreen) {
        int miniWidth = 640;
        int miniHeight = 360;
        SDL_SetWindowSize(window, static_cast<int>(static_cast<float>(miniWidth) * dpiScale), static_cast<int>(static_cast<float>(miniHeight) * dpiScale));
        centerWindow();
    } else if (!miniWindow && !fullscreen) {
        SDL_SetWindowSize(window, static_cast<int>(static_cast<float>(windowWidth) * dpiScale), static_cast<int>(static_cast<float>(windowHeight) * dpiScale));
        centerWindow();
    }
    
    // Update renderer
    if (renderer) {
        SDL_RenderSetLogicalSize(renderer, windowWidth, windowHeight);
    }
}

void App::setFullscreen(bool enabled) {
    fullscreen = enabled;
    applySettings();
    saveSettings();
}

void App::setMiniWindow(bool enabled) {
    miniWindow = enabled;
    applySettings();
    saveSettings();
}

App::WindowMode App::getWindowMode() const {
    if (fullscreen) return WINDOW_MODE_FULLSCREEN;
    if (miniWindow) return WINDOW_MODE_MINI;
    return WINDOW_MODE_WINDOWED;
}

void App::setWindowMode(WindowMode mode) {
    switch (mode) {
        case WINDOW_MODE_FULLSCREEN:
            setFullscreen(true);
            setMiniWindow(false);
            break;
        case WINDOW_MODE_MINI:
            setFullscreen(false);
            setMiniWindow(true);
            break;
        case WINDOW_MODE_WINDOWED:
            setFullscreen(false);
            setMiniWindow(false);
            break;
    }
}

void App::parseCommandLine(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--fullscreen" || arg == "-f") {
            fullscreen = true;
        } else if (arg == "--windowed" || arg == "-w") {
            fullscreen = false;
            miniWindow = false;
        } else if (arg == "--mini" || arg == "-m") {
            miniWindow = true;
        } else if (arg == "--editor" || arg == "-e") {
            // Editor mode will be handled by main
        } else if (arg == "--vsync" || arg == "-v") {
            settings.vsync = true;
        } else if (arg == "--no-vsync") {
            settings.vsync = false;
        } else if (arg == "--high-contrast") {
            settings.highContrast = true;
        } else if (arg == "--width" && i + 1 < argc) {
            windowWidth = std::stoi(argv[++i]);
        } else if (arg == "--height" && i + 1 < argc) {
            windowHeight = std::stoi(argv[++i]);
        } else if (arg == "--player" && i + 1 < argc) {
            settings.playerName = argv[++i];
        }
    }
}