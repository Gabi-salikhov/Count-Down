#include "hud.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>

HUD::HUD(const std::string& id, const std::string& name, 
         float x, float y, float width, float height, 
         InputManager* inputManager)
    : UIElement(id, name, UI_ELEMENT_PANEL, inputManager),
      score(0),
      highScore(0),
      combo(0),
      health(100.0f),
      maxHealth(100.0f),
      energy(100.0f),
      maxEnergy(100.0f),
      timeRemaining(300.0f), // 5 minutes
      scoreAnimationActive(false),
      scoreAnimationTime(0.0f),
      scoreAnimationDuration(0.5f),
      comboAnimationActive(false),
      comboAnimationTime(0.0f),
      comboAnimationDuration(0.5f)
{
    setBounds(x, y, width, height);
    setPivot(0.5f, 0.5f);
}

HUD::~HUD() {
    cleanup();
}

bool HUD::init() {
    // Create all HUD components
    createTopPanel();
    createBottomPanel();
    createLeftPanel();
    createRightPanel();
    
    createScoreDisplay();
    createHealthDisplay();
    createEnergyDisplay();
    createTimerDisplay();
    createRadarDisplay();
    
    return true;
}

void HUD::cleanup() {
    // Clean up all child elements
    children.clear();
    
    // Clear unique pointers
    topPanel.reset();
    bottomPanel.reset();
    leftPanel.reset();
    rightPanel.reset();
    scoreLabel.reset();
    highScoreLabel.reset();
    comboLabel.reset();
    healthPanel.reset();
    healthLabel.reset();
    energyPanel.reset();
    energyLabel.reset();
    timerLabel.reset();
    timerPanel.reset();
    radarPanel.reset();
    radarLabel.reset();
    
    powerupPanels.clear();
    powerupLabels.clear();
    achievementPanels.clear();
    achievementLabels.clear();
}

void HUD::update(float deltaTime) {
    UIElement::update(deltaTime);
    
    // Update animations
    updateScoreAnimation(deltaTime);
    updateComboAnimation(deltaTime);
    updateAchievementAnimations(deltaTime);
    
    // Update timer
    if (timeRemaining > 0.0f) {
        timeRemaining -= deltaTime;
        if (timeRemaining < 0.0f) {
            timeRemaining = 0.0f;
        }
    }
    
    // Update display values
    if (scoreLabel) {
        scoreLabel->setText("SCORE: " + std::to_string(score));
    }
    
    if (highScoreLabel) {
        highScoreLabel->setText("HIGH: " + std::to_string(highScore));
    }
    
    if (comboLabel && combo > 1) {
        comboLabel->setText("COMBO x" + std::to_string(combo));
        comboLabel->setVisible(true);
    } else if (comboLabel) {
        comboLabel->setVisible(false);
    }
    
    if (healthLabel) {
        healthLabel->setText(std::to_string(static_cast<int>(health)) + "/" + 
                            std::to_string(static_cast<int>(maxHealth)));
    }
    
    if (energyLabel) {
        energyLabel->setText(std::to_string(static_cast<int>(energy)) + "/" + 
                            std::to_string(static_cast<int>(maxEnergy)));
    }
    
    if (timerLabel) {
        int minutes = static_cast<int>(timeRemaining) / 60;
        int seconds = static_cast<int>(timeRemaining) % 60;
        timerLabel->setText(std::to_string(minutes) + ":" + 
                           (seconds < 10 ? "0" : "") + std::to_string(seconds));
    }
}

void HUD::render(SDL_Renderer* renderer) {
    if (!visible) return;
    
    // Apply transformations
    applyAnimationTransform();
    
    // Render all child elements
    for (auto& child : children) {
        child->render(renderer);
    }
}

bool HUD::handleEvent(const SDL_Event& event) {
    // Handle events for children first
    for (auto& child : children) {
        if (child->handleEvent(event)) {
            return true;
        }
    }
    
    // HUD itself doesn't handle input by default
    return false;
}

bool HUD::isPointInside(float px, float py) const {
    // HUD covers the entire screen area
    return true;
}

void HUD::setScore(int score) {
    if (this->score != score) {
        this->score = score;
        scoreAnimationActive = true;
        scoreAnimationTime = 0.0f;
    }
}

void HUD::addScore(int points) {
    setScore(score + points);
}

void HUD::setHighScore(int highScore) {
    this->highScore = highScore;
}

void HUD::setCombo(int combo) {
    if (this->combo != combo) {
        this->combo = combo;
        comboAnimationActive = true;
        comboAnimationTime = 0.0f;
    }
}

void HUD::addCombo(int amount) {
    setCombo(combo + amount);
}

void HUD::setHealth(float health) {
    this->health = std::max(0.0f, std::min(health, maxHealth));
}

void HUD::setMaxHealth(float maxHealth) {
    this->maxHealth = maxHealth;
    if (health > maxHealth) {
        health = maxHealth;
    }
}

void HUD::setEnergy(float energy) {
    this->energy = std::max(0.0f, std::min(energy, maxEnergy));
}

void HUD::setMaxEnergy(float maxEnergy) {
    this->maxEnergy = maxEnergy;
    if (energy > maxEnergy) {
        energy = maxEnergy;
    }
}

void HUD::setTimeRemaining(float time) {
    this->timeRemaining = std::max(0.0f, time);
}

void HUD::updateEnemyPositions(const std::vector<std::pair<float, float>>& positions) {
    enemyPositions = positions;
}

void HUD::clearEnemyPositions() {
    enemyPositions.clear();
}

void HUD::activatePowerup(const std::string& name, float duration) {
    // Implementation for power-up activation
    // This would create visual indicators for active power-ups
}

void HUD::deactivatePowerup(const std::string& name) {
    // Implementation for power-up deactivation
}

bool HUD::isPowerupActive(const std::string& name) const {
    // Implementation to check if power-up is active
    return false;
}

void HUD::showAchievement(const std::string& title, const std::string& description) {
    // Implementation for showing achievement notifications
    // This would create a popup panel that slides in from the top
}

void HUD::hideAchievement(const std::string& title) {
    // Implementation for hiding achievement notifications
}

void HUD::setLayoutMode(bool compactMode) {
    if (compactMode) {
        updateCompactLayout();
    } else {
        updateFullLayout();
    }
}

bool HUD::isCompactMode() const {
    // Implementation to check current layout mode
    return false;
}

void HUD::createTopPanel() {
    topPanel = std::make_unique<Panel>("top_panel", "Top Panel", 
                                       x, y - height/2 + 40, width, 80, 
                                       inputManager);
    topPanel->setBackgroundColor({10, 12, 15, 180});
    topPanel->setBorderColor({0, 229, 255, 80});
    topPanel->setBorderWidth(1.0f);
    topPanel->setCornerRadius(4.0f);
    topPanel->setGridEnabled(false);
    addChild(std::move(topPanel));
}

void HUD::createBottomPanel() {
    bottomPanel = std::make_unique<Panel>("bottom_panel", "Bottom Panel", 
                                          x, y + height/2 - 40, width, 60, 
                                          inputManager);
    bottomPanel->setBackgroundColor({10, 12, 15, 180});
    bottomPanel->setBorderColor({0, 229, 255, 80});
    bottomPanel->setBorderWidth(1.0f);
    bottomPanel->setCornerRadius(4.0f);
    bottomPanel->setGridEnabled(false);
    addChild(std::move(bottomPanel));
}

void HUD::createLeftPanel() {
    leftPanel = std::make_unique<Panel>("left_panel", "Left Panel", 
                                        x - width/2 + 60, y, 120, height - 160, 
                                        inputManager);
    leftPanel->setBackgroundColor({10, 12, 15, 180});
    leftPanel->setBorderColor({0, 229, 255, 80});
    leftPanel->setBorderWidth(1.0f);
    leftPanel->setCornerRadius(4.0f);
    leftPanel->setGridEnabled(false);
    addChild(std::move(leftPanel));
}

void HUD::createRightPanel() {
    rightPanel = std::make_unique<Panel>("right_panel", "Right Panel", 
                                         x + width/2 - 60, y, 120, height - 160, 
                                         inputManager);
    rightPanel->setBackgroundColor({10, 12, 15, 180});
    rightPanel->setBorderColor({0, 229, 255, 80});
    rightPanel->setBorderWidth(1.0f);
    rightPanel->setCornerRadius(4.0f);
    rightPanel->setGridEnabled(false);
    addChild(std::move(rightPanel));
}

void HUD::createScoreDisplay() {
    scoreLabel = std::make_unique<Label>("score_label", "Score Label", 
                                         "SCORE: 0", 
                                         x - width/2 + 20, y - height/2 + 20, 
                                         200, 30, inputManager);
    scoreLabel->setTextColor({0, 229, 255, 255});
    scoreLabel->setShadowEnabled(true);
    scoreLabel->setShadowColor({0, 0, 0, 128});
    scoreLabel->setShadowOffset(2, 2);
    scoreLabel->setFloatingAnimation(true, 0.5f);
    topPanel->addChild(std::move(scoreLabel));
    
    highScoreLabel = std::make_unique<Label>("highscore_label", "High Score Label", 
                                             "HIGH: 0", 
                                             x - width/2 + 20, y - height/2 + 50, 
                                             200, 30, inputManager);
    highScoreLabel->setTextColor({255, 209, 102, 255});
    highScoreLabel->setShadowEnabled(true);
    highScoreLabel->setShadowColor({0, 0, 0, 128});
    highScoreLabel->setShadowOffset(2, 2);
    topPanel->addChild(std::move(highScoreLabel));
    
    comboLabel = std::make_unique<Label>("combo_label", "Combo Label", 
                                         "COMBO x1", 
                                         x - width/2 + 20, y - height/2 + 80, 
                                         200, 30, inputManager);
    comboLabel->setTextColor({155, 107, 255, 255});
    comboLabel->setShadowEnabled(true);
    comboLabel->setShadowColor({0, 0, 0, 128});
    comboLabel->setShadowOffset(2, 2);
    comboLabel->setFloatingAnimation(true, 1.0f);
    topPanel->addChild(std::move(comboLabel));
}

void HUD::createHealthDisplay() {
    healthPanel = std::make_unique<Panel>("health_panel", "Health Panel", 
                                          x - width/2 + 20, y + height/2 - 30, 
                                          200, 20, inputManager);
    healthPanel->setBackgroundColor({50, 0, 0, 180});
    healthPanel->setBorderColor({255, 0, 0, 100});
    healthPanel->setBorderWidth(1.0f);
    healthPanel->setCornerRadius(10.0f);
    healthPanel->setGridEnabled(false);
    bottomPanel->addChild(std::move(healthPanel));
    
    healthLabel = std::make_unique<Label>("health_label", "Health Label", 
                                          "100/100", 
                                          x - width/2 + 110, y + height/2 - 20, 
                                          80, 20, inputManager);
    healthLabel->setTextColor({255, 255, 255, 255});
    healthLabel->setShadowEnabled(true);
    healthLabel->setShadowColor({0, 0, 0, 128});
    healthLabel->setShadowOffset(1, 1);
    bottomPanel->addChild(std::move(healthLabel));
}

void HUD::createEnergyDisplay() {
    energyPanel = std::make_unique<Panel>("energy_panel", "Energy Panel", 
                                          x - width/2 + 240, y + height/2 - 30, 
                                          200, 20, inputManager);
    energyPanel->setBackgroundColor({0, 0, 50, 180});
    energyPanel->setBorderColor({0, 100, 255, 100});
    energyPanel->setBorderWidth(1.0f);
    energyPanel->setCornerRadius(10.0f);
    energyPanel->setGridEnabled(false);
    bottomPanel->addChild(std::move(energyPanel));
    
    energyLabel = std::make_unique<Label>("energy_label", "Energy Label", 
                                          "100/100", 
                                          x - width/2 + 330, y + height/2 - 20, 
                                          80, 20, inputManager);
    energyLabel->setTextColor({255, 255, 255, 255});
    energyLabel->setShadowEnabled(true);
    energyLabel->setShadowColor({0, 0, 0, 128});
    energyLabel->setShadowOffset(1, 1);
    bottomPanel->addChild(std::move(energyLabel));
}

void HUD::createTimerDisplay() {
    timerPanel = std::make_unique<Panel>("timer_panel", "Timer Panel", 
                                         x + width/2 - 100, y - height/2 + 20, 
                                         80, 30, inputManager);
    timerPanel->setBackgroundColor({10, 12, 15, 180});
    timerPanel->setBorderColor({255, 255, 255, 100});
    timerPanel->setBorderWidth(1.0f);
    timerPanel->setCornerRadius(4.0f);
    timerPanel->setGridEnabled(false);
    topPanel->addChild(std::move(timerPanel));
    
    timerLabel = std::make_unique<Label>("timer_label", "Timer Label", 
                                         "5:00", 
                                         x + width/2 - 60, y - height/2 + 35, 
                                         80, 30, inputManager);
    timerLabel->setTextColor({255, 255, 255, 255});
    timerLabel->setShadowEnabled(true);
    timerLabel->setShadowColor({0, 0, 0, 128});
    timerLabel->setShadowOffset(2, 2);
    timerLabel->setFloatingAnimation(true, 0.3f);
    topPanel->addChild(std::move(timerLabel));
}

void HUD::createRadarDisplay() {
    radarPanel = std::make_unique<Panel>("radar_panel", "Radar Panel", 
                                         x + width/2 - 140, y + height/2 - 140, 
                                         120, 120, inputManager);
    radarPanel->setBackgroundColor({10, 12, 15, 180});
    radarPanel->setBorderColor({0, 229, 255, 100});
    radarPanel->setBorderWidth(1.0f);
    radarPanel->setCornerRadius(60.0f); // Make it circular
    radarPanel->setGridEnabled(true);
    radarPanel->setGridColor({0, 229, 255, 20});
    radarPanel->setGridSize(20.0f);
    rightPanel->addChild(std::move(radarPanel));
    
    radarLabel = std::make_unique<Label>("radar_label", "Radar Label", 
                                         "RADAR", 
                                         x + width/2 - 100, y + height/2 - 160, 
                                         80, 20, inputManager);
    radarLabel->setTextColor({0, 229, 255, 255});
    radarLabel->setShadowEnabled(true);
    radarLabel->setShadowColor({0, 0, 0, 128});
    radarLabel->setShadowOffset(1, 1);
    rightPanel->addChild(std::move(radarLabel));
}

void HUD::updateScoreAnimation(float deltaTime) {
    if (scoreAnimationActive) {
        scoreAnimationTime += deltaTime;
        if (scoreAnimationTime >= scoreAnimationDuration) {
            scoreAnimationTime = scoreAnimationDuration;
            scoreAnimationActive = false;
        }
    }
}

void HUD::updateComboAnimation(float deltaTime) {
    if (comboAnimationActive) {
        comboAnimationTime += deltaTime;
        if (comboAnimationTime >= comboAnimationDuration) {
            comboAnimationTime = comboAnimationDuration;
            comboAnimationActive = false;
        }
    }
}

void HUD::updateAchievementAnimations(float deltaTime) {
    // Update achievement notification animations
    // This would handle sliding in/out animations for achievement popups
}

void HUD::renderHealthBar(SDL_Renderer* renderer) {
    if (!healthPanel) return;
    
    // Calculate health percentage
    float healthPercent = health / maxHealth;
    
    // Render health bar fill
    SDL_Rect healthFill = {
        static_cast<int>(healthPanel->getX() + 2),
        static_cast<int>(healthPanel->getY() + 2),
        static_cast<int>((healthPanel->getWidth() - 4) * healthPercent),
        static_cast<int>(healthPanel->getHeight() - 4)
    };
    
    // Color based on health level
    SDL_Color healthColor;
    if (healthPercent > 0.6f) {
        healthColor = {0, 255, 0, 255}; // Green
    } else if (healthPercent > 0.3f) {
        healthColor = {255, 255, 0, 255}; // Yellow
    } else {
        healthColor = {255, 0, 0, 255}; // Red
    }
    
    SDL_SetRenderDrawColor(renderer, healthColor.r, healthColor.g, healthColor.b, healthColor.a);
    SDL_RenderFillRect(renderer, &healthFill);
}

void HUD::renderEnergyBar(SDL_Renderer* renderer) {
    if (!energyPanel) return;
    
    // Calculate energy percentage
    float energyPercent = energy / maxEnergy;
    
    // Render energy bar fill
    SDL_Rect energyFill = {
        static_cast<int>(energyPanel->getX() + 2),
        static_cast<int>(energyPanel->getY() + 2),
        static_cast<int>((energyPanel->getWidth() - 4) * energyPercent),
        static_cast<int>(energyPanel->getHeight() - 4)
    };
    
    // Energy color (blue)
    SDL_SetRenderDrawColor(renderer, 0, 100, 255, 255);
    SDL_RenderFillRect(renderer, &energyFill);
}

void HUD::renderRadar(SDL_Renderer* renderer) {
    if (!radarPanel) return;
    
    // Render radar background
    radarPanel->render(renderer);
    
    // Render player position (center of radar)
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_Rect playerDot = {
        static_cast<int>(radarPanel->getX() + radarPanel->getWidth() / 2 - 2),
        static_cast<int>(radarPanel->getY() + radarPanel->getHeight() / 2 - 2),
        4, 4
    };
    SDL_RenderFillRect(renderer, &playerDot);
    
    // Render enemy positions
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    for (const auto& pos : enemyPositions) {
        // Convert world position to radar position
        float radarX = radarPanel->getX() + radarPanel->getWidth() / 2 + pos.first * 0.1f;
        float radarY = radarPanel->getY() + radarPanel->getHeight() / 2 + pos.second * 0.1f;
        
        // Check if position is within radar bounds
        if (radarX >= radarPanel->getX() && radarX <= radarPanel->getX() + radarPanel->getWidth() &&
            radarY >= radarPanel->getY() && radarY <= radarPanel->getY() + radarPanel->getHeight()) {
            
            SDL_Rect enemyDot = {
                static_cast<int>(radarX - 2),
                static_cast<int>(radarY - 2),
                4, 4
            };
            SDL_RenderFillRect(renderer, &enemyDot);
        }
    }
}

void HUD::updateCompactLayout() {
    // Implementation for compact HUD layout
    // This would hide non-essential elements and rearrange the remaining ones
}

void HUD::updateFullLayout() {
    // Implementation for full HUD layout
    // This would show all elements in their standard positions
}