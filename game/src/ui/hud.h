#ifndef HUD_H
#define HUD_H

#include "uielement.h"
#include "button.h"
#include "label.h"
#include "panel.h"
#include <memory>
#include <vector>

class HUD : public UIElement {
private:
    // HUD panels
    std::unique_ptr<Panel> topPanel;
    std::unique_ptr<Panel> bottomPanel;
    std::unique_ptr<Panel> leftPanel;
    std::unique_ptr<Panel> rightPanel;
    
    // Score display
    std::unique_ptr<Label> scoreLabel;
    std::unique_ptr<Label> highScoreLabel;
    std::unique_ptr<Label> comboLabel;
    
    // Health/energy display
    std::unique_ptr<Panel> healthPanel;
    std::unique_ptr<Label> healthLabel;
    std::unique_ptr<Panel> energyPanel;
    std::unique_ptr<Label> energyLabel;
    
    // Timer display
    std::unique_ptr<Label> timerLabel;
    std::unique_ptr<Panel> timerPanel;
    
    // Radar/Minimap
    std::unique_ptr<Panel> radarPanel;
    std::unique_ptr<Label> radarLabel;
    
    // Power-up indicators
    std::vector<std::unique_ptr<Panel>> powerupPanels;
    std::vector<std::unique_ptr<Label>> powerupLabels;
    
    // Achievement notifications
    std::vector<std::unique_ptr<Panel>> achievementPanels;
    std::vector<std::unique_ptr<Label>> achievementLabels;
    
    // Game state
    int score;
    int highScore;
    int combo;
    float health;
    float maxHealth;
    float energy;
    float maxEnergy;
    float timeRemaining;
    
    // Animation states
    bool scoreAnimationActive;
    float scoreAnimationTime;
    float scoreAnimationDuration;
    
    bool comboAnimationActive;
    float comboAnimationTime;
    float comboAnimationDuration;
    
    // Radar data
    std::vector<std::pair<float, float>> enemyPositions;
    
public:
    HUD(const std::string& id, const std::string& name, 
        float x, float y, float width, float height, 
        InputManager* inputManager);
    
    virtual ~HUD();
    
    // Core methods
    virtual bool init() override;
    virtual void cleanup() override;
    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) override;
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event) override;
    virtual bool isPointInside(float px, float py) const override;
    
    // HUD-specific methods
    // Score management
    void setScore(int score);
    void addScore(int points);
    int getScore() const { return score; }
    
    void setHighScore(int highScore);
    int getHighScore() const { return highScore; }
    
    void setCombo(int combo);
    void addCombo(int amount);
    int getCombo() const { return combo; }
    
    // Health/energy management
    void setHealth(float health);
    void setMaxHealth(float maxHealth);
    float getHealth() const { return health; }
    float getMaxHealth() const { return maxHealth; }
    
    void setEnergy(float energy);
    void setMaxEnergy(float maxEnergy);
    float getEnergy() const { return energy; }
    float getMaxEnergy() const { return maxEnergy; }
    
    // Timer management
    void setTimeRemaining(float time);
    float getTimeRemaining() const { return timeRemaining; }
    
    // Radar management
    void updateEnemyPositions(const std::vector<std::pair<float, float>>& positions);
    void clearEnemyPositions();
    
    // Power-up management
    void activatePowerup(const std::string& name, float duration);
    void deactivatePowerup(const std::string& name);
    bool isPowerupActive(const std::string& name) const;
    
    // Achievement management
    void showAchievement(const std::string& title, const std::string& description);
    void hideAchievement(const std::string& title);
    
    // Layout management
    void setLayoutMode(bool compactMode);
    bool isCompactMode() const;
    
protected:
    void createTopPanel();
    void createBottomPanel();
    void createLeftPanel();
    void createRightPanel();
    
    void createScoreDisplay();
    void createHealthDisplay();
    void createEnergyDisplay();
    void createTimerDisplay();
    void createRadarDisplay();
    
    void updateScoreAnimation(float deltaTime);
    void updateComboAnimation(float deltaTime);
    void updateAchievementAnimations(float deltaTime);
    
    void renderHealthBar(SDL_Renderer* renderer);
    void renderEnergyBar(SDL_Renderer* renderer);
    void renderRadar(SDL_Renderer* renderer);
    
    void updateCompactLayout();
    void updateFullLayout();
};

#endif // HUD_H