#ifndef MENUSTATE_H
#define MENUSTATE_H

#include "../core/statemanager.h"
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include <memory>

class MenuState : public GameState {
private:
    // UI Elements
    std::unique_ptr<UIElement> mainPanel;
    std::unique_ptr<UIButton> playButton;
    std::unique_ptr<UIButton> editorButton;
    std::unique_ptr<UIButton> highScoresButton;
    std::unique_ptr<UIButton> settingsButton;
    std::unique_ptr<UIButton> quitButton;
    std::unique_ptr<UILabel> titleLabel;
    std::unique_ptr<UILabel> subtitleLabel;
    std::unique_ptr<UILabel> versionLabel;
    
    // Animation state
    float titleAnimationTime;
    float buttonAnimationTime;
    bool buttonsVisible;
    
    // Background effects
    float starfieldOffset;
    std::vector<std::pair<float, float>> stars;
    
    // Input handling
    bool handleMenuNavigation();
    
public:
    MenuState(App* app, GameStateManager* stateManager);
    ~MenuState();
    
    bool init() override;
    void cleanup() override;
    
    void update(float deltaTime) override;
    void render() override;
    void handleEvent(const SDL_Event& event) override;
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    
    // UI Event handlers
    void onPlayButton();
    void onEditorButton();
    void onHighScoresButton();
    void onSettingsButton();
    void onQuitButton();
    
    // Animation methods
    void updateTitleAnimation(float deltaTime);
    void updateButtonAnimations(float deltaTime);
    void updateBackgroundEffects(float deltaTime);
    
    // Background rendering
    void drawStarfield();
    void drawGridBackground();
    void drawHolographicTitle();
    
    // Input handling
    void handleKeyboardInput(const SDL_Event& event);
    void handleMouseInput(const SDL_Event& event);
    void handleControllerInput(const SDL_Event& event);
    
    // UI management
    void createMainMenu();
    void createTitleScreen();
    void createButtonGrid();
    void setupEventHandlers();
    
    // State transitions
    void transitionToPlayState();
    void transitionToEditorState();
    void transitionToHighScoresState();
    void transitionToSettingsState();
    
    // Animation helpers
    void fadeInElement(UIElement* element, float duration = 1.0f);
    void fadeOutElement(UIElement* element, float duration = 1.0f);
    void slideInElement(UIElement* element, float startX, float duration = 1.0f);
    void slideOutElement(UIElement* element, float endX, float duration = 1.0f);
    
    // Visual effects
    void createGlowEffect(float x, float y, float radius, SDL_Color color, float intensity = 1.0f);
    void createScanlineEffect(float y, float width, float speed = 100.0f);
    void createParticleBurst(float x, float y, int count = 20);
    
    // Configuration
    void loadMenuConfiguration();
    void saveMenuConfiguration();
    
    // Debug
    void renderDebugInfo();
    void printMenuStats();
};

#endif // MENUSTATE_H