#include "resourcemanager.h"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <filesystem>

ResourceManager::ResourceManager(SDL_Renderer* renderer) 
    : renderer(renderer), defaultTexture(nullptr), defaultFont(nullptr) {
}

ResourceManager::~ResourceManager() {
    cleanup();
}

bool ResourceManager::init() {
    // Initialize SDL_image for image loading
    int imgFlags = IMG_INIT_PNG | IMG_INIT_JPG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        std::cerr << "SDL_image could not initialize! SDL_image Error: " << IMG_GetError() << std::endl;
        return false;
    }
    
    // Initialize SDL_ttf for font loading
    if (TTF_Init() == -1) {
        std::cerr << "SDL_ttf could not initialize! SDL_ttf Error: " << TTF_GetError() << std::endl;
        return false;
    }
    
    // Initialize SDL_mixer for sound loading
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "SDL_mixer could not initialize! SDL_mixer Error: " << Mix_GetError() << std::endl;
        return false;
    }
    
    // Configure font paths
    configureFontPaths();
    
    // Create default resources
    createDefaultTexture();
    createDefaultFont();
    
    // Preload common resources
    preloadCommonResources();
    
    return true;
}

void ResourceManager::cleanup() {
    // Clear all textures
    clearTextures();
    
    // Clear all fonts
    clearFonts();
    
    // Clear all sounds
    clearSounds();
    
    // Clear all music
    clearMusic();
    
    // Cleanup default resources
    if (defaultTexture) {
        cleanupTexture(defaultTexture);
        defaultTexture = nullptr;
    }
    
    if (defaultFont) {
        cleanupFont(defaultFont);
        defaultFont = nullptr;
    }
}

// Texture management
bool ResourceManager::loadTexture(const std::string& name, const std::string& path) {
    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface) {
        std::cerr << "Unable to load image " << path << "! SDL_image Error: " << IMG_GetError() << std::endl;
        return false;
    }
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    
    if (!texture) {
        std::cerr << "Unable to create texture from " << path << "! SDL Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    textures[name] = texture;
    return true;
}

SDL_Texture* ResourceManager::loadTextureFromFile(const std::string& name, const std::string& path) {
    if (hasTexture(name)) {
        return getTexture(name);
    }
    
    return loadTexture(name, path) ? getTexture(name) : nullptr;
}

SDL_Texture* ResourceManager::createTextureFromSurface(SDL_Surface* surface) {
    if (!surface) return nullptr;
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        std::cerr << "Unable to create texture from surface! SDL Error: " << SDL_GetError() << std::endl;
    }
    
    return texture;
}

SDL_Texture* ResourceManager::getTexture(const std::string& name) const {
    auto it = textures.find(name);
    return it != textures.end() ? it->second : defaultTexture;
}

bool ResourceManager::hasTexture(const std::string& name) const {
    return textures.find(name) != textures.end();
}

void ResourceManager::removeTexture(const std::string& name) {
    auto it = textures.find(name);
    if (it != textures.end()) {
        cleanupTexture(it->second);
        textures.erase(it);
    }
}

void ResourceManager::clearTextures() {
    for (auto& pair : textures) {
        cleanupTexture(pair.second);
    }
    textures.clear();
}

// Font management
bool ResourceManager::loadFont(const std::string& name, const std::string& path, int size) {
    TTF_Font* font = loadFontWithFallback(path, size);
    if (!font) {
        std::cerr << "Unable to load font " << path << " at size " << size << "! SDL_ttf Error: " << TTF_GetError() << std::endl;
        return false;
    }
    
    fonts[name] = font;
    return true;
}

TTF_Font* ResourceManager::loadFontFromFile(const std::string& name, const std::string& path, int size) {
    if (hasFont(name)) {
        return getFont(name);
    }
    
    return loadFont(name, path, size) ? getFont(name) : nullptr;
}

TTF_Font* ResourceManager::getFont(const std::string& name) const {
    auto it = fonts.find(name);
    return it != fonts.end() ? it->second : defaultFont;
}

bool ResourceManager::hasFont(const std::string& name) const {
    return fonts.find(name) != fonts.end();
}

void ResourceManager::removeFont(const std::string& name) {
    auto it = fonts.find(name);
    if (it != fonts.end()) {
        cleanupFont(it->second);
        fonts.erase(it);
    }
}

void ResourceManager::clearFonts() {
    for (auto& pair : fonts) {
        cleanupFont(pair.second);
    }
    fonts.clear();
}

// Sound management
bool ResourceManager::loadSound(const std::string& name, const std::string& path) {
    Mix_Chunk* sound = Mix_LoadWAV(path.c_str());
    if (!sound) {
        std::cerr << "Unable to load sound " << path << "! SDL_mixer Error: " << Mix_GetError() << std::endl;
        return false;
    }
    
    sounds[name] = sound;
    return true;
}

Mix_Chunk* ResourceManager::loadSoundFromFile(const std::string& name, const std::string& path) {
    if (hasSound(name)) {
        return getSound(name);
    }
    
    return loadSound(name, path) ? getSound(name) : nullptr;
}

Mix_Chunk* ResourceManager::getSound(const std::string& name) const {
    auto it = sounds.find(name);
    return it != sounds.end() ? it->second : nullptr;
}

bool ResourceManager::hasSound(const std::string& name) const {
    return sounds.find(name) != sounds.end();
}

void ResourceManager::removeSound(const std::string& name) {
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        cleanupSound(it->second);
        sounds.erase(it);
    }
}

void ResourceManager::clearSounds() {
    for (auto& pair : sounds) {
        cleanupSound(pair.second);
    }
    sounds.clear();
}

// Music management
bool ResourceManager::loadMusic(const std::string& name, const std::string& path) {
    Mix_Music* music = Mix_LoadMUS(path.c_str());
    if (!music) {
        std::cerr << "Unable to load music " << path << "! SDL_mixer Error: " << Mix_GetError() << std::endl;
        return false;
    }
    
    this->music[name] = music;
    return true;
}

Mix_Music* ResourceManager::loadMusicFromFile(const std::string& name, const std::string& path) {
    if (hasMusic(name)) {
        return getMusic(name);
    }
    
    return loadMusic(name, path) ? getMusic(name) : nullptr;
}

Mix_Music* ResourceManager::getMusic(const std::string& name) const {
    auto it = music.find(name);
    return it != music.end() ? it->second : nullptr;
}

bool ResourceManager::hasMusic(const std::string& name) const {
    return music.find(name) != music.end();
}

void ResourceManager::removeMusic(const std::string& name) {
    auto it = music.find(name);
    if (it != music.end()) {
        cleanupMusic(it->second);
        music.erase(it);
    }
}

void ResourceManager::clearMusic() {
    for (auto& pair : music) {
        cleanupMusic(pair.second);
    }
    music.clear();
}

// Resource creation
SDL_Texture* ResourceManager::createTextTexture(const std::string& text, const std::string& fontName, SDL_Color color) {
    TTF_Font* font = getFont(fontName);
    if (!font) return nullptr;
    
    SDL_Surface* surface = createTextSurface(text, font, color);
    if (!surface) return nullptr;
    
    SDL_Texture* texture = createTextureFromSurface(surface);
    SDL_FreeSurface(surface);
    
    return texture;
}

SDL_Texture* ResourceManager::createGlowingTextTexture(const std::string& text, const std::string& fontName, SDL_Color color, int glowSize) {
    TTF_Font* font = getFont(fontName);
    if (!font) return nullptr;
    
    SDL_Surface* surface = createGlowingTextSurface(text, font, color, glowSize);
    if (!surface) return nullptr;
    
    SDL_Texture* texture = createTextureFromSurface(surface);
    SDL_FreeSurface(surface);
    
    return texture;
}

SDL_Texture* ResourceManager::createHologramTextTexture(const std::string& text, const std::string& fontName, SDL_Color color) {
    TTF_Font* font = getFont(fontName);
    if (!font) return nullptr;
    
    SDL_Surface* surface = createHologramTextSurface(text, font, color);
    if (!surface) return nullptr;
    
    SDL_Texture* texture = createTextureFromSurface(surface);
    SDL_FreeSurface(surface);
    
    return texture;
}

// Resource hot-reloading
void ResourceManager::reloadAllResources() {
    // Reload textures
    for (auto& pair : textures) {
        reloadTexture(pair.first);
    }
    
    // Reload fonts
    for (auto& pair : fonts) {
        reloadFont(pair.first);
    }
    
    // Reload sounds
    for (auto& pair : sounds) {
        reloadSound(pair.first);
    }
    
    // Reload music
    for (auto& pair : music) {
        reloadMusic(pair.first);
    }
}

void ResourceManager::reloadTexture(const std::string& name) {
    // For now, just remove and reload - in a real implementation, you'd track the original path
    removeTexture(name);
    // TODO: Track original paths for reloading
}

void ResourceManager::reloadFont(const std::string& name) {
    // For now, just remove and reload - in a real implementation, you'd track the original path
    removeFont(name);
    // TODO: Track original paths for reloading
}

void ResourceManager::reloadSound(const std::string& name) {
    // For now, just remove and reload - in a real implementation, you'd track the original path
    removeSound(name);
    // TODO: Track original paths for reloading
}

void ResourceManager::reloadMusic(const std::string& name) {
    // For now, just remove and reload - in a real implementation, you'd track the original path
    removeMusic(name);
    // TODO: Track original paths for reloading
}

// Batch operations
void ResourceManager::preloadCommonResources() {
    // Load common textures
    loadTextureFromFile("ui_button", "assets/ui/button.png");
    loadTextureFromFile("ui_panel", "assets/ui/panel.png");
    loadTextureFromFile("radar_bg", "assets/ui/radar_bg.png");
    loadTextureFromFile("player_ship", "assets/sprites/player_ship.png");
    loadTextureFromFile("enemy_basic", "assets/sprites/enemy_basic.png");
    loadTextureFromFile("powerup_health", "assets/sprites/powerup_health.png");
    loadTextureFromFile("powerup_weapon", "assets/sprites/powerup_weapon.png");
    
    // Load common fonts
    loadFontFromFile("ui_font", "assets/fonts/Orbitron-Regular.ttf", 24);
    loadFontFromFile("title_font", "assets/fonts/Orbitron-Bold.ttf", 48);
    loadFontFromFile("score_font", "assets/fonts/Rajdhani-Regular.ttf", 32);
    
    // Load common sounds
    loadSoundFromFile("shoot", "assets/sounds/shoot.wav");
    loadSoundFromFile("explosion", "assets/sounds/explosion.wav");
    loadSoundFromFile("powerup", "assets/sounds/powerup.wav");
    loadSoundFromFile("hit", "assets/sounds/hit.wav");
    
    // Load common music
    loadMusicFromFile("bgm_main", "assets/music/main_theme.mp3");
    loadMusicFromFile("bgm_game", "assets/music/gameplay.mp3");
}

void ResourceManager::unloadUnusedResources() {
    // In a real implementation, you'd track resource usage and unload unused ones
    // For now, this is a placeholder
}

// Debugging
void ResourceManager::printResourceStats() const {
    std::cout << "Resource Statistics:" << std::endl;
    std::cout << "  Textures: " << getTextureCount() << std::endl;
    std::cout << "  Fonts: " << getFontCount() << std::endl;
    std::cout << "  Sounds: " << getSoundCount() << std::endl;
    std::cout << "  Music: " << getMusicCount() << std::endl;
}

void ResourceManager::validateResources() const {
    // Validate textures
    for (const auto& pair : textures) {
        if (!pair.second) {
            std::cerr << "Warning: Texture '" << pair.first << "' is null" << std::endl;
        }
    }
    
    // Validate fonts
    for (const auto& pair : fonts) {
        if (!pair.second) {
            std::cerr << "Warning: Font '" << pair.first << "' is null" << std::endl;
        }
    }
    
    // Validate sounds
    for (const auto& pair : sounds) {
        if (!pair.second) {
            std::cerr << "Warning: Sound '" << pair.first << "' is null" << std::endl;
        }
    }
    
    // Validate music
    for (const auto& pair : music) {
        if (!pair.second) {
            std::cerr << "Warning: Music '" << pair.first << "' is null" << std::endl;
        }
    }
}

// Utility methods
SDL_Surface* ResourceManager::createTextSurface(const std::string& text, TTF_Font* font, SDL_Color color) {
    if (!font || text.empty()) return nullptr;
    
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (!surface) {
        std::cerr << "Unable to render text surface! SDL_ttf Error: " << TTF_GetError() << std::endl;
    }
    
    return surface;
}

SDL_Surface* ResourceManager::createGlowingTextSurface(const std::string& text, TTF_Font* font, SDL_Color color, int glowSize) {
    if (!font || text.empty()) return nullptr;
    
    // Create the main text surface
    SDL_Surface* mainSurface = createTextSurface(text, font, color);
    if (!mainSurface) return nullptr;
    
    // Create a larger surface for the glow effect
    int w = mainSurface->w + glowSize * 2;
    int h = mainSurface->h + glowSize * 2;
    
    SDL_Surface* glowSurface = SDL_CreateRGBSurface(0, w, h, 32, 0, 0, 0, 0);
    if (!glowSurface) {
        SDL_FreeSurface(mainSurface);
        return nullptr;
    }
    
    // Fill with transparent color
    SDL_FillRect(glowSurface, nullptr, SDL_MapRGBA(glowSurface->format, 0, 0, 0, 0));
    
    // Create a dimmed version of the text for the glow
    SDL_Color glowColor = { color.r / 2, color.g / 2, color.b / 2, color.a / 2 };
    SDL_Surface* glowTextSurface = createTextSurface(text, font, glowColor);
    if (!glowTextSurface) {
        SDL_FreeSurface(mainSurface);
        SDL_FreeSurface(glowSurface);
        return nullptr;
    }
    
    // Blit the glow text multiple times to create a glow effect
    for (int x = -glowSize; x <= glowSize; x++) {
        for (int y = -glowSize; y <= glowSize; y++) {
            if (x * x + y * y <= glowSize * glowSize) { // Circular glow
                SDL_Rect dstRect = { glowSize + x, glowSize + y, glowTextSurface->w, glowTextSurface->h };
                SDL_BlitSurface(glowTextSurface, nullptr, glowSurface, &dstRect);
            }
        }
    }
    
    // Blit the main text on top
    SDL_Rect dstRect = { glowSize, glowSize, mainSurface->w, mainSurface->h };
    SDL_BlitSurface(mainSurface, nullptr, glowSurface, &dstRect);
    
    // Cleanup
    SDL_FreeSurface(mainSurface);
    SDL_FreeSurface(glowTextSurface);
    
    return glowSurface;
}

SDL_Surface* ResourceManager::createHologramTextSurface(const std::string& text, TTF_Font* font, SDL_Color color) {
    if (!font || text.empty()) return nullptr;
    
    // Create the main text surface
    SDL_Surface* mainSurface = createTextSurface(text, font, color);
    if (!mainSurface) return nullptr;
    
    // Create a larger surface for the hologram effect
    int w = mainSurface->w + 4;
    int h = mainSurface->h + 4;
    
    SDL_Surface* hologramSurface = SDL_CreateRGBSurface(0, w, h, 32, 0, 0, 0, 0);
    if (!hologramSurface) {
        SDL_FreeSurface(mainSurface);
        return nullptr;
    }
    
    // Fill with transparent color
    SDL_FillRect(hologramSurface, nullptr, SDL_MapRGBA(hologramSurface->format, 0, 0, 0, 0));
    
    // Create cyan glow effect
    SDL_Color cyanColor = { 0, 229, 255, 128 }; // Neon cyan
    SDL_Surface* glowSurface = createGlowingTextSurface(text, font, cyanColor, 2);
    if (glowSurface) {
        SDL_BlitSurface(glowSurface, nullptr, hologramSurface, nullptr);
        SDL_FreeSurface(glowSurface);
    }
    
    // Create purple outline
    SDL_Color purpleColor = { 155, 107, 255, 255 }; // Purple
    SDL_Surface* outlineSurface = createTextSurface(text, font, purpleColor);
    if (outlineSurface) {
        // Blit outline with offset to create border effect
        for (int x = -1; x <= 1; x++) {
            for (int y = -1; y <= 1; y++) {
                if (x != 0 || y != 0) {
                    SDL_Rect dstRect = { 2 + x, 2 + y, outlineSurface->w, outlineSurface->h };
                    SDL_BlitSurface(outlineSurface, nullptr, hologramSurface, &dstRect);
                }
            }
        }
        SDL_FreeSurface(outlineSurface);
    }
    
    // Blit the main text on top
    SDL_Rect dstRect = { 2, 2, mainSurface->w, mainSurface->h };
    SDL_BlitSurface(mainSurface, nullptr, hologramSurface, &dstRect);
    
    // Cleanup
    SDL_FreeSurface(mainSurface);
    
    return hologramSurface;
}

// Helper methods
void ResourceManager::createDefaultTexture() {
    // Create a 1x1 white texture as default
    Uint32 rmask, gmask, bmask, amask;
    
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
    rmask = 0xff000000;
    gmask = 0x00ff0000;
    bmask = 0x0000ff00;
    amask = 0x000000ff;
#else
    rmask = 0x000000ff;
    gmask = 0x0000ff00;
    bmask = 0x00ff0000;
    amask = 0xff000000;
#endif
    
    SDL_Surface* surface = SDL_CreateRGBSurface(0, 1, 1, 32, rmask, gmask, bmask, amask);
    if (surface) {
        SDL_FillRect(surface, nullptr, SDL_MapRGBA(surface->format, 255, 255, 255, 255));
        defaultTexture = createTextureFromSurface(surface);
        SDL_FreeSurface(surface);
    }
}

void ResourceManager::createDefaultFont() {
    // Try to load a default font
    defaultFont = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);
    if (!defaultFont) {
        defaultFont = TTF_OpenFont("/System/Library/Fonts/Arial.ttf", 16);
        if (!defaultFont) {
            defaultFont = TTF_OpenFont("C:\\Windows\\Fonts\\arial.ttf", 16);
        }
    }
}

void ResourceManager::cleanupTexture(SDL_Texture* texture) {
    if (texture) {
        SDL_DestroyTexture(texture);
    }
}

void ResourceManager::cleanupFont(TTF_Font* font) {
    if (font) {
        TTF_CloseFont(font);
    }
}

void ResourceManager::cleanupSound(Mix_Chunk* sound) {
    if (sound) {
        Mix_FreeChunk(sound);
    }
}

void ResourceManager::cleanupMusic(Mix_Music* music) {
    if (music) {
        Mix_FreeMusic(music);
    }
}

// Font path configuration
void ResourceManager::configureFontPaths() {
    // Add common font paths
    fontPaths.push_back("assets/fonts/");
    fontPaths.push_back("/usr/share/fonts/");
    fontPaths.push_back("/System/Library/Fonts/");
    fontPaths.push_back("C:\\Windows\\Fonts\\");
    
    // Add custom font paths if they exist
    if (std::filesystem::exists("fonts/")) {
        fontPaths.push_back("fonts/");
    }
}

std::string ResourceManager::findFontFile(const std::string& fontName) const {
    // Check if it's already a full path
    if (std::filesystem::exists(fontName)) {
        return fontName;
    }
    
    // Check in configured font paths
    for (const auto& path : fontPaths) {
        std::string fullPath = path + fontName;
        if (std::filesystem::exists(fullPath)) {
            return fullPath;
        }
        
        // Try with common extensions
        for (const auto& ext : {".ttf", ".otf", ".ttc", ".fon"}) {
            fullPath = path + fontName + ext;
            if (std::filesystem::exists(fullPath)) {
                return fullPath;
            }
        }
    }
    
    return "";
}

TTF_Font* ResourceManager::loadFontWithFallback(const std::string& path, int size) {
    // Try to load the specified font
    std::string fullPath = findFontFile(path);
    if (!fullPath.empty()) {
        TTF_Font* font = TTF_OpenFont(fullPath.c_str(), size);
        if (font) return font;
    }
    
    // Fallback to default font
    return TTF_OpenFont(defaultFont ? TTF_FontFaceFamilyName(defaultFont) : "sans-serif", size);
}