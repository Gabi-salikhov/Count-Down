#ifndef APP_H
#define APP_H

#include <SDL2/SDL.h>
#include <memory>
#include <string>
#include <map>

// Forward declarations
class GameStateManager;
class ResourceManager;
class UIManager;
class InputManager;

class App {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    std::unique_ptr<GameStateManager> gameStateManager;
    std::unique_ptr<ResourceManager> resourceManager;
    std::unique_ptr<UIManager> uiManager;
    std::unique_ptr<InputManager> inputManager;
    
    bool running;
    bool fullscreen;
    bool miniWindow;
    int windowWidth;
    int windowHeight;
    float dpiScale;
    
    // Timing
    Uint32 lastFrameTime;
    float deltaTime;
    float fixedDeltaTime;
    float accumulator;
    
    // Settings
    struct Settings {
        bool fullscreen;
        bool miniWindow;
        int windowWidth;
        int windowHeight;
        float masterVolume;
        float musicVolume;
        float sfxVolume;
        bool vsync;
        bool highContrast;
        float uiScale;
        std::string playerName;
        std::map<std::string, std::string> keyBindings;
    } settings;
    
    void loadSettings();
    void saveSettings();
    void applySettings();
    
public:
    App();
    ~App();
    
    bool init(int argc, char* argv[]);
    void run();
    void cleanup();
    
    // Window management
    void toggleFullscreen();
    void toggleMiniWindow();
    void setWindowSize(int width, int height);
    void centerWindow();
    
    // Getters
    SDL_Window* getWindow() const { return window; }
    SDL_Renderer* getRenderer() const { return renderer; }
    float getDPIScale() const { return dpiScale; }
    const Settings& getSettings() const { return settings; }
    
    // Setters
    void setFullscreen(bool enabled);
    void setMiniWindow(bool enabled);
    
    // Timing
    float getDeltaTime() const { return deltaTime; }
    float getFixedDeltaTime() const { return fixedDeltaTime; }
    
    // Resource access
    class ResourceManager* getResourceManager() { return resourceManager.get(); }
    class UIManager* getUIManager() { return uiManager.get(); }
    class InputManager* getInputManager() { return inputManager.get(); }
    class GameStateManager* getGameStateManager() { return gameStateManager.get(); }
    
    // Command line parsing
    void parseCommandLine(int argc, char* argv[]);
    
    // Window mode flags
    enum WindowMode {
        WINDOW_MODE_WINDOWED,
        WINDOW_MODE_FULLSCREEN,
        WINDOW_MODE_MINI
    };
    
    WindowMode getWindowMode() const;
    void setWindowMode(WindowMode mode);
};

#endif // APP_H