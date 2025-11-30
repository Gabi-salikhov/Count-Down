#include "statemanager.h"
#include "app.h"
#include "resourcemanager.h"
#include "uimanager.h"
#include "inputmanager.h"
#include <algorithm>
#include <iostream>
#include <map>

GameStateManager::GameStateManager(App* appPtr)
    : app(appPtr), currentState(nullptr), previousState(nullptr),
      shouldChangeState(false), nextStateName("") {
}

GameStateManager::~GameStateManager() {
    cleanup();
}

bool GameStateManager::init() {
    // Initialize all registered states here
    return true;
}

void GameStateManager::cleanup() {
    // Clean up all states
    for (auto& state : states) {
        if (state && state->isActiveState()) {
            state->cleanup();
        }
    }
    states.clear();
    currentState = nullptr;
    previousState = nullptr;
}

void GameStateManager::update(float deltaTime) {
    if (shouldChangeState) {
        changeState(nextStateName);
        shouldChangeState = false;
    }
    
    if (currentState) {
        currentState->update(deltaTime);
    }
}

void GameStateManager::render() {
    if (currentState) {
        currentState->render();
    }
}

void GameStateManager::changeState(const std::string& stateName) {
    // Find the state
    auto it = std::find_if(states.begin(), states.end(),
        [&stateName](const std::unique_ptr<GameState>& state) {
            return state->getStateData("name") == stateName;
        });
    
    if (it != states.end()) {
        GameState* newState = it->get();
        
        if (currentState) {
            currentState->onExit();
            previousState = currentState;
        }
        
        currentState = newState;
        currentState->onEnter();
    }
}

void GameStateManager::pushState(const std::string& stateName) {
    // Find the state
    auto it = std::find_if(states.begin(), states.end(),
        [&stateName](const std::unique_ptr<GameState>& state) {
            return state->getStateData("name") == stateName;
        });
    
    if (it != states.end()) {
        GameState* newState = it->get();
        
        if (currentState) {
            currentState->onPause();
        }
        
        currentState = newState;
        currentState->onEnter();
    }
}

void GameStateManager::popState() {
    if (currentState && previousState) {
        currentState->onExit();
        currentState = previousState;
        currentState->onResume();
        previousState = nullptr;
    }
}

void GameStateManager::registerState(const std::string& name, std::unique_ptr<GameState> state) {
    state->setStateData("name", name);
    states.push_back(std::move(state));
}

bool GameStateManager::hasState(const std::string& name) const {
    return std::any_of(states.begin(), states.end(),
        [&name](const std::unique_ptr<GameState>& state) {
            return state->getStateData("name") == name;
        });
}

void GameStateManager::clearStates() {
    for (auto& state : states) {
        if (state && state->isActiveState()) {
            state->onExit();
        }
    }
    states.clear();
    currentState = nullptr;
    previousState = nullptr;
}

void GameStateManager::handleEvent(const SDL_Event& event) {
    if (currentState) {
        currentState->handleEvent(event);
    }
}

// GameState implementation
GameState::GameState(App* appPtr, GameStateManager* stateManagerPtr)
    : app(appPtr), stateManager(stateManagerPtr), isActive(false), isPaused(false) {
}

GameState::~GameState() {
}

SDL_Renderer* GameState::getRenderer() const {
    return app ? app->getRenderer() : nullptr;
}

SDL_Window* GameState::getWindow() const {
    return app ? app->getWindow() : nullptr;
}

ResourceManager* GameState::getResourceManager() const {
    return app ? app->getResourceManager() : nullptr;
}

UIManager* GameState::getUIManager() const {
    return app ? app->getUIManager() : nullptr;
}

InputManager* GameState::getInputManager() const {
    return app ? app->getInputManager() : nullptr;
}

void GameState::setClearColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (getRenderer()) {
        SDL_SetRenderDrawColor(getRenderer(), r, g, b, a);
    }
}

void GameState::clearScreen() {
    if (getRenderer()) {
        SDL_RenderClear(getRenderer());
    }
}

void GameState::present() {
    if (getRenderer()) {
        SDL_RenderPresent(getRenderer());
    }
}

void GameState::changeToState(const std::string& stateName) {
    if (stateManager) {
        stateManager->changeState(stateName);
    }
}

void GameState::pushState(const std::string& stateName) {
    if (stateManager) {
        stateManager->pushState(stateName);
    }
}

void GameState::popState() {
    if (stateManager) {
        stateManager->popState();
    }
}

bool GameState::isKeyPressed(SDL_Scancode key) const {
    InputManager* input = getInputManager();
    return input && input->isKeyPressed(key);
}

bool GameState::isKeyReleased(SDL_Scancode key) const {
    InputManager* input = getInputManager();
    return input && input->isKeyReleased(key);
}

bool GameState::isKeyHeld(SDL_Scancode key) const {
    InputManager* input = getInputManager();
    return input && input->isKeyHeld(key);
}

bool GameState::isMouseButtonPressed(int button) const {
    InputManager* input = getInputManager();
    return input && input->isMouseButtonPressed(button);
}

bool GameState::isMouseButtonReleased(int button) const {
    InputManager* input = getInputManager();
    return input && input->isMouseButtonReleased(button);
}

bool GameState::isMouseButtonHeld(int button) const {
    InputManager* input = getInputManager();
    return input && input->isMouseButtonHeld(button);
}

int GameState::getMouseX() const {
    InputManager* input = getInputManager();
    return input ? input->getMouseX() : 0;
}

int GameState::getMouseY() const {
    InputManager* input = getInputManager();
    return input ? input->getMouseY() : 0;
}

int GameState::getMouseRelativeX() const {
    InputManager* input = getInputManager();
    return input ? input->getMouseRelativeX() : 0;
}

int GameState::getMouseRelativeY() const {
    InputManager* input = getInputManager();
    return input ? input->getMouseRelativeY() : 0;
}

void GameState::drawText(const std::string& text, int x, int y, SDL_Color color, int fontSize) {
    (void)text; (void)x; (void)y; (void)color; (void)fontSize; // Mark as used to avoid unused parameter warnings
    UIManager* ui = getUIManager();
    if (ui) {
        // This would be implemented using the UI manager's text rendering
        // For now, just a placeholder
    }
}

void GameState::drawButton(const std::string& text, int x, int y, int width, int height, SDL_Color color, SDL_Color hoverColor) {
    (void)text; (void)x; (void)y; (void)width; (void)height; (void)color; (void)hoverColor; // Mark as used to avoid unused parameter warnings
    UIManager* ui = getUIManager();
    if (ui) {
        // This would be implemented using the UI manager's button rendering
        // For now, just a placeholder
    }
}

bool GameState::isMouseOverButton(int x, int y, int width, int height) const {
    int mouseX = getMouseX();
    int mouseY = getMouseY();
    return mouseX >= x && mouseX <= x + width && mouseY >= y && mouseY <= y + height;
}

void GameState::setStateData(const std::string& key, const std::string& value) {
    stateData[key] = value;
}

std::string GameState::getStateData(const std::string& key, const std::string& defaultValue) const {
    auto it = stateData.find(key);
    return it != stateData.end() ? it->second : defaultValue;
}