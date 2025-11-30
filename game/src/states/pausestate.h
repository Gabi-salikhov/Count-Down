#ifndef PAUSESTATE_H
#define PAUSESTATE_H

#include "../core/statemanager.h"
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include <memory>

class PauseState : public GameState {
private:
    // UI Elements
    std::unique_ptr<UIElement> pausePanel;
    std::unique_ptr<UILabel> titleLabel;
    std::unique_ptr<UILabel> subtitleLabel;
    std::unique_ptr<UIButton> resumeButton;
    std::unique_ptr<UIButton> restartButton;
    std::unique_ptr<UIButton> menuButton;
    std::unique_ptr<UIButton> settingsButton;
    std::unique_ptr<UIButton> quitButton;
    
    // Animation state
    float panelAnimationTime;
    float buttonAnimationTime;
    bool buttonsVisible;
    
    // Background effects
    float vignetteIntensity;
    float scanlineOffset;
    
    // Input handling
    bool handlePauseInput();
    
    // UI Event handlers
    void onResumeButton();
    void onRestartButton();
    void onMenuButton();
    void onSettingsButton();
    void onQuitButton();
    
    // Animation methods
    void updatePanelAnimation(float deltaTime);
    void updateButtonAnimations(float deltaTime);
    void updateBackgroundEffects(float deltaTime);
    
    // Visual effects
    void createVignetteEffect(float intensity);
    void createScanlineEffect(float offset);
    void createGlowEffect(float x, float y, float radius, SDL_Color color);
    
    // UI management
    void createPauseMenu();
    void setupEventHandlers();
    
public:
    PauseState(App* app, GameStateManager* stateManager);
    ~PauseState();
    
    bool init() override;
    void cleanup() override;
    
    void update(float deltaTime) override;
    void render() override;
    void handleEvent(const SDL_Event& event) override;
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    
    // State transitions
    void transitionToPlayState();
    void transitionToMenuState();
    void transitionToSettingsState();
    void transitionToQuitState();
    
    // Animation helpers
    void fadeInElement(UIElement* element, float duration = 1.0f);
    void fadeOutElement(UIElement* element, float duration = 1.0f);
    void slideInElement(UIElement* element, float startY, float duration = 1.0f);
    void slideOutElement(UIElement* element, float endY, float duration = 1.0f);
    
    // Configuration
    void loadPauseConfiguration();
    void savePauseConfiguration();
    
    // Debug
    void renderDebugInfo();
};

#endif // PAUSESTATE_H