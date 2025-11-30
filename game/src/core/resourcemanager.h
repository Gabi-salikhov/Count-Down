#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

// Forward declarations
class SDL_Renderer;

class ResourceManager {
private:
    SDL_Renderer* renderer;
    
    // Textures
    std::unordered_map<std::string, SDL_Texture*> textures;
    
    // Fonts
    std::unordered_map<std::string, TTF_Font*> fonts;
    std::vector<std::string> fontPaths;
    
    // Sounds
    std::unordered_map<std::string, Mix_Chunk*> sounds;
    std::unordered_map<std::string, Mix_Music*> music;
    
    // Default resources
    SDL_Texture* defaultTexture;
    TTF_Font* defaultFont;
    
    // Resource loading helpers
    bool loadTexture(const std::string& name, const std::string& path);
    bool loadFont(const std::string& name, const std::string& path, int size);
    bool loadSound(const std::string& name, const std::string& path);
    bool loadMusic(const std::string& name, const std::string& path);
    
    // Font fallback system
    TTF_Font* loadFontWithFallback(const std::string& path, int size);
    
public:
    ResourceManager(SDL_Renderer* renderer);
    ~ResourceManager();
    
    bool init();
    void cleanup();
    
    // Texture management
    SDL_Texture* loadTextureFromFile(const std::string& name, const std::string& path);
    SDL_Texture* createTextureFromSurface(SDL_Surface* surface);
    SDL_Texture* getTexture(const std::string& name) const;
    bool hasTexture(const std::string& name) const;
    void removeTexture(const std::string& name);
    void clearTextures();
    
    // Font management
    TTF_Font* loadFontFromFile(const std::string& name, const std::string& path, int size);
    TTF_Font* getFont(const std::string& name) const;
    bool hasFont(const std::string& name) const;
    void removeFont(const std::string& name);
    void clearFonts();
    
    // Sound management
    Mix_Chunk* loadSoundFromFile(const std::string& name, const std::string& path);
    Mix_Music* loadMusicFromFile(const std::string& name, const std::string& path);
    Mix_Chunk* getSound(const std::string& name) const;
    Mix_Music* getMusic(const std::string& name) const;
    bool hasSound(const std::string& name) const;
    bool hasMusic(const std::string& name) const;
    void removeSound(const std::string& name);
    void removeMusic(const std::string& name);
    void clearSounds();
    void clearMusic();
    
    // Resource creation
    SDL_Texture* createTextTexture(const std::string& text, const std::string& fontName, SDL_Color color);
    SDL_Texture* createGlowingTextTexture(const std::string& text, const std::string& fontName, SDL_Color color, int glowSize = 2);
    SDL_Texture* createHologramTextTexture(const std::string& text, const std::string& fontName, SDL_Color color);
    
    // Default resources
    SDL_Texture* getDefaultTexture() const { return defaultTexture; }
    TTF_Font* getDefaultFont() const { return defaultFont; }
    
    // Resource statistics
    size_t getTextureCount() const { return textures.size(); }
    size_t getFontCount() const { return fonts.size(); }
    size_t getSoundCount() const { return sounds.size(); }
    size_t getMusicCount() const { return music.size(); }
    
    // Resource hot-reloading (for development)
    void reloadAllResources();
    void reloadTexture(const std::string& name);
    void reloadFont(const std::string& name);
    void reloadSound(const std::string& name);
    void reloadMusic(const std::string& name);
    
    // Batch operations
    void preloadCommonResources();
    void unloadUnusedResources();
    
    // Debugging
    void printResourceStats() const;
    void validateResources() const;
    
    // Utility methods
    static SDL_Surface* createTextSurface(const std::string& text, TTF_Font* font, SDL_Color color);
    static SDL_Surface* createGlowingTextSurface(const std::string& text, TTF_Font* font, SDL_Color color, int glowSize = 2);
    static SDL_Surface* createHologramTextSurface(const std::string& text, TTF_Font* font, SDL_Color color);
    
private:
    // Helper methods
    void createDefaultTexture();
    void createDefaultFont();
    void cleanupTexture(SDL_Texture* texture);
    void cleanupFont(TTF_Font* font);
    void cleanupSound(Mix_Chunk* sound);
    void cleanupMusic(Mix_Music* music);
    
    // Font path configuration
    void configureFontPaths();
    std::string findFontFile(const std::string& fontName) const;
};

// Resource handle class for RAII
template<typename T>
class ResourceHandle {
private:
    T* resource;
    ResourceManager* manager;
    std::string name;
    
public:
    ResourceHandle(ResourceManager* resourceManager, const std::string& resourceName)
        : manager(manager), name(name), resource(nullptr) {
        // This is a base class - derived classes will implement specific resource types
    }
    
    ~ResourceHandle() {
        if (resource) {
            // Manager will handle cleanup
        }
    }
    
    T* get() const { return resource; }
    T* operator->() const { return resource; }
    bool isValid() const { return resource != nullptr; }
    
    // Disable copying
    ResourceHandle(const ResourceHandle&) = delete;
    ResourceHandle& operator=(const ResourceHandle&) = delete;
    
    // Enable moving
    ResourceHandle(ResourceHandle&& other) noexcept
        : resource(other.resource), manager(other.manager), name(std::move(other.name)) {
        other.resource = nullptr;
    }
    
    ResourceHandle& operator=(ResourceHandle&& other) noexcept {
        if (this != &other) {
            resource = other.resource;
            manager = other.manager;
            name = std::move(other.name);
            other.resource = nullptr;
        }
        return *this;
    }
};

// Specialized resource handles
using TextureHandle = ResourceHandle<SDL_Texture>;
using FontHandle = ResourceHandle<TTF_Font>;
using SoundHandle = ResourceHandle<Mix_Chunk>;
using MusicHandle = ResourceHandle<Mix_Music>;

#endif // RESOURCEMANAGER_H