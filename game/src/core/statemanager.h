#ifndef STATEMANAGER_H
#define STATEMANAGER_H

#include <SDL2/SDL.h>
#include <memory>
#include <vector>
#include <string>
#include <map>

// Forward declarations
class App;
class GameState;

class GameStateManager {
private:
    App* app;
    std::vector<std::unique_ptr<GameState>> states;
    GameState* currentState;
    GameState* previousState;
    bool shouldChangeState;
    std::string nextStateName;
    
public:
    GameStateManager(App* app);
    ~GameStateManager();
    
    bool init();
    void cleanup();
    
    void update(float deltaTime);
    void render();
    
    void changeState(const std::string& stateName);
    void pushState(const std::string& stateName);
    void popState();
    
    void registerState(const std::string& name, std::unique_ptr<GameState> state);
    
    GameState* getCurrentState() const { return currentState; }
    GameState* getPreviousState() const { return previousState; }
    
    // State management helpers
    bool hasState(const std::string& name) const;
    void clearStates();
    
    // Event handling
    void handleEvent(const SDL_Event& event);
};

// Abstract base class for all game states
class GameState {
protected:
    App* app;
    GameStateManager* stateManager;
    bool isActive;
    bool isPaused;
    
public:
    GameState(App* app, GameStateManager* stateManager);
    virtual ~GameState();
    
    virtual bool init() = 0;
    virtual void cleanup() = 0;
    
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;
    
    virtual void handleEvent(const SDL_Event& event) = 0;
    virtual void onEnter() = 0;
    virtual void onExit() = 0;
    virtual void onPause() = 0;
    virtual void onResume() = 0;
    
    // State management
    void setActive(bool active) { isActive = active; }
    bool isActiveState() const { return isActive; }
    
    void setPaused(bool paused) { isPaused = paused; }
    bool isPausedState() const { return isPaused; }
    
    // Helper methods
    App* getApp() const { return app; }
    GameStateManager* getStateManager() const { return stateManager; }
    
    // Resource access
    class SDL_Renderer* getRenderer() const;
    class SDL_Window* getWindow() const;
    class ResourceManager* getResourceManager() const;
    class UIManager* getUIManager() const;
    class InputManager* getInputManager() const;
    
    // Common functionality
    void setClearColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255);
    void clearScreen();
    void present();
    
    // State transitions
    void changeToState(const std::string& stateName);
    void pushState(const std::string& stateName);
    void popState();
    
    // Input helpers
    bool isKeyPressed(SDL_Scancode key) const;
    bool isKeyReleased(SDL_Scancode key) const;
    bool isKeyHeld(SDL_Scancode key) const;
    
    bool isMouseButtonPressed(int button) const;
    bool isMouseButtonReleased(int button) const;
    bool isMouseButtonHeld(int button) const;
    
    int getMouseX() const;
    int getMouseY() const;
    int getMouseRelativeX() const;
    int getMouseRelativeY() const;
    
    // Common UI helpers
    void drawText(const std::string& text, int x, int y, SDL_Color color, int fontSize = 24);
    void drawButton(const std::string& text, int x, int y, int width, int height, SDL_Color color, SDL_Color hoverColor);
    bool isMouseOverButton(int x, int y, int width, int height) const;
    
    // State-specific data
    void setStateData(const std::string& key, const std::string& value);
    std::string getStateData(const std::string& key, const std::string& defaultValue = "") const;
    
private:
    std::map<std::string, std::string> stateData;
};

#endif // STATEMANAGER_H