#ifndef HIGHSCORESSTATE_H
#define HIGHSCORESSTATE_H

#include "../core/statemanager.h"
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include <memory>
#include <vector>
#include <string>

struct HighScoreEntry {
    std::string name;
    int score;
    std::string date;
    int level;
    float time;
    std::string difficulty;
    
    HighScoreEntry(const std::string& n, int s, const std::string& d, int l, float t, const std::string& diff)
        : name(n), score(s), date(d), level(l), time(t), difficulty(diff) {}
};

class HighScoresState : public GameState {
private:
    // UI Elements
    std::unique_ptr<UIElement> scoresPanel;
    std::unique_ptr<UILabel> titleLabel;
    std::unique_ptr<UILabel> subtitleLabel;
    std::unique_ptr<UIElement> scoresList;
    std::unique_ptr<UIButton> backButton;
    std::unique_ptr<UIButton> clearButton;
    std::unique_ptr<UIButton> exportButton;
    std::unique_ptr<UIButton> importButton;
    
    // High scores data
    std::vector<HighScoreEntry> highScores;
    std::vector<std::unique_ptr<UIElement>> scoreItems;
    int selectedScoreIndex;
    
    // Animation state
    float listAnimationTime;
    float itemAnimationTime;
    bool itemsVisible;
    
    // Background effects
    float starfieldOffset;
    std::vector<std::pair<float, float>> stars;
    
    // Input handling
    bool handleScoresInput();
    
    // UI Event handlers
    void onBackButton();
    void onClearButton();
    void onExportButton();
    void onImportButton();
    void onScoreItemClicked(int index);
    
    // Animation methods
    void updateListAnimation(float deltaTime);
    void updateItemAnimations(float deltaTime);
    void updateBackgroundEffects(float deltaTime);
    
    // Background rendering
    void drawStarfield();
    void drawGridBackground();
    void drawHolographicTitle();
    
    // Score management
    void loadHighScores();
    void saveHighScores();
    void addHighScore(const std::string& name, int score, int level, float time, const std::string& difficulty);
    void removeHighScore(int index);
    void clearHighScores();
    void sortHighScores();
    void updateScoreList();
    
    // Export/Import
    void exportHighScores();
    void importHighScores();
    std::string exportToCSV();
    void importFromCSV(const std::string& data);
    
    // UI management
    void createScoresList();
    void createScoreItems();
    void setupEventHandlers();
    
    // Visual effects
    void createGlowEffect(float x, float y, float radius, SDL_Color color);
    void createScanlineEffect(float y, float width, float speed = 100.0f);
    void createParticleBurst(float x, float y, int count = 20);
    
    // Score rendering
    void renderScoreItem(int index, float x, float y, float width, float height);
    void renderScoreHighlight(int index);
    void renderScoreRank(int rank, float x, float y);
    void renderScoreName(const std::string& name, float x, float y);
    void renderScoreValue(int score, float x, float y);
    void renderScoreDate(const std::string& date, float x, float y);
    void renderScoreLevel(int level, float x, float y);
    void renderScoreTime(float time, float x, float y);
    void renderScoreDifficulty(const std::string& difficulty, float x, float y);
    
    // Animation helpers
    void fadeInElement(UIElement* element, float duration = 1.0f);
    void fadeOutElement(UIElement* element, float duration = 1.0f);
    void slideInElement(UIElement* element, float startY, float duration = 1.0f);
    void slideOutElement(UIElement* element, float endY, float duration = 1.0f);
    
    // Configuration
    void loadScoresConfiguration();
    void saveScoresConfiguration();
    
    // Debug
    void renderDebugInfo();
    void printScoresStats();
    
public:
    HighScoresState(App* app, GameStateManager* stateManager);
    ~HighScoresState();
    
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
    void transitionToMenuState();
    
    // Score access
    const std::vector<HighScoreEntry>& getHighScores() const { return highScores; }
    int getHighScoreCount() const { return highScores.size(); }
    HighScoreEntry getHighScore(int index) const;
    int getHighestScore() const;
    std::string getTopPlayer() const;
    
    // Score management
    void addScore(const std::string& name, int score, int level, float time, const std::string& difficulty);
    void removeScore(int index);
    void clearAllScores();
    void updateScore(int index, const std::string& name, int score);
    
    // Filter and search
    std::vector<HighScoreEntry> filterByDifficulty(const std::string& difficulty) const;
    std::vector<HighScoreEntry> filterByLevel(int level) const;
    std::vector<HighScoreEntry> searchByName(const std::string& name) const;
    std::vector<HighScoreEntry> getTopScores(int count) const;
    
    // Statistics
    int getTotalScores() const;
    int getAverageScore() const;
    int getHighestLevel() const;
    float getAverageTime() const;
    std::string getMostCommonDifficulty() const;
    
    // Animation helpers
    void animateScoreEntry(int index, float delay = 0.0f);
    void animateScoreRemoval(int index);
    
    // Configuration
    void setMaxScores(int max);
    int getMaxScores() const;
    
    // Debug helpers
    void enableDebugMode();
    void disableDebugMode();
    void setDebugInfo(bool enabled);
    
private:
    bool debugMode;
    bool showDebugInfo;
    int maxScores;
    int debugFrameCount;
    float debugUpdateTime;
    float debugRenderTime;
};

#endif // HIGHSCORESSTATE_H