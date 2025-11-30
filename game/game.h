#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <random>
#include <chrono>
#include <memory>
#include <map>
#include <string>

// Game states
enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER,
    STATE_HIGH_SCORES
};

// Difficulty adjustment levels
enum DifficultyLevel {
    DIFFICULTY_EASY,
    DIFFICULTY_NORMAL,
    DIFFICULTY_HARD,
    DIFFICULTY_EXPERT,
    DIFFICULTY_MASTER
};

// Performance metrics
enum PerformanceMetric {
    METRIC_ACCURACY,
    METRIC_SURVIVAL_TIME,
    METRIC_SCORE_RATE,
    METRIC_POWERUP_COLLECTION,
    METRIC_ENEMY_DEFEATS,
    METRIC_DAMAGE_TAKEN,
    METRIC_COMBO_ACHIEVEMENT
};

// Power-up types
enum PowerUpType {
    POWERUP_SPEED,
    POWERUP_SHIELD,
    POWERUP_MULTIPLIER,
    POWERUP_TIME,
    POWERUP_WEAPON
};

// Enemy types
enum EnemyType {
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_HEAVY,
    ENEMY_BOSS
};

class Game {
private:
    // SDL components
    SDL_Window* window;
    SDL_Renderer* renderer;
    TTF_Font* font;
    TTF_Font* largeFont;
    SDL_Texture* backgroundTexture;
    SDL_Texture* starfieldTexture;
    
    // SOTA: Dynamic Adaptive Difficulty System
    struct AdaptiveDifficultySystem {
        // Player performance tracking
        struct PlayerProfile {
            float skillRating;           // Overall skill rating (0-100)
            float reactionTime;          // Average reaction time in seconds
            float accuracy;              // Shot accuracy percentage
            float survivalTrend;         // Trend in survival time
            float scoreEfficiency;       // Score per second ratio
            int comboPeak;               // Highest combo achieved
            float powerupCollectionRate; // Powerups collected per minute
            float damageTakenRate;       // Damage taken per minute
            int enemiesDefeated;         // Total enemies defeated
            float difficultyPreference;  // Player's preferred difficulty (0-1)
            
            // Performance history for trend analysis
            std::vector<float> recentScores;      // Last 10 game scores
            std::vector<float> recentSurvivalTimes; // Last 10 survival times
            std::vector<int> recentComboPeaks;    // Last 10 combo peaks
            
            // Adaptive parameters
            float currentDifficultyMultiplier;    // Current difficulty multiplier
            DifficultyLevel currentDifficultyLevel; // Current difficulty level
            float lastAdjustmentTime;             // Time since last adjustment
            float performanceScore;               // Current performance score (0-100)
            
            // Constructor
            PlayerProfile() : skillRating(50.0f), reactionTime(0.3f), accuracy(0.5f),
                            survivalTrend(0.0f), scoreEfficiency(0.0f), comboPeak(0),
                            powerupCollectionRate(0.0f), damageTakenRate(0.0f),
                            enemiesDefeated(0), difficultyPreference(0.5f),
                            currentDifficultyMultiplier(1.0f), currentDifficultyLevel(DIFFICULTY_NORMAL),
                            lastAdjustmentTime(0.0f), performanceScore(50.0f) {
                recentScores.reserve(10);
                recentSurvivalTimes.reserve(10);
                recentComboPeaks.reserve(10);
            }
        } playerProfile;
        
        // Real-time performance metrics
        struct RealTimeMetrics {
            float shotsFired;            // Total shots fired
            float shotsHit;              // Total shots hit
            float enemiesHit;            // Enemies hit by player
            float timeSinceLastHit;      // Time since last successful hit
            float timeSinceLastDamage;   // Time since last damage taken
            float currentCombo;          // Current combo multiplier
            float comboTimer;            // Time remaining for combo
            float timeSurvived;          // Time survived in current session
            float scoreRate;             // Score earned per second
            float powerupsCollected;     // Powerups collected in session
            float damageTaken;           // Damage taken in session
            float lastAdjustmentScore;   // Performance score at last adjustment
            
            // Constructor
            RealTimeMetrics() : shotsFired(0), shotsHit(0), enemiesHit(0),
                              timeSinceLastHit(0.0f), timeSinceLastDamage(0.0f),
                              currentCombo(1.0f), comboTimer(0.0f), timeSurvived(0.0f),
                              scoreRate(0.0f), powerupsCollected(0), damageTaken(0),
                              lastAdjustmentScore(50.0f) {}
        } realTimeMetrics;
        
        // AI-driven behavior patterns
        struct AIBehaviorPatterns {
            float aggressionLevel;       // Enemy aggression (0-1)
            float intelligenceLevel;     // Enemy intelligence (0-1)
            float evasionAbility;        // Enemy evasion capability (0-1)
            float predictionAccuracy;    // Enemy prediction accuracy (0-1)
            float resourceConservation;  // Enemy resource management (0-1)
            float adaptability;          // How quickly enemies adapt (0-1)
            
            // Constructor
            AIBehaviorPatterns() : aggressionLevel(0.5f), intelligenceLevel(0.5f),
                                 evasionAbility(0.3f), predictionAccuracy(0.4f),
                                 resourceConservation(0.6f), adaptability(0.5f) {}
        } aiBehavior;
        
        // Difficulty adjustment parameters
        struct DifficultyParameters {
            float adjustmentThreshold;   // Performance score threshold for adjustment
            float adjustmentFrequency;   // Minimum time between adjustments (seconds)
            float maxDifficultyMultiplier; // Maximum difficulty multiplier
            float minDifficultyMultiplier; // Minimum difficulty multiplier
            float learningRate;          // How quickly the system learns
            float explorationFactor;     // Random exploration factor
            
            // Constructor
            DifficultyParameters() : adjustmentThreshold(15.0f), adjustmentFrequency(30.0f),
                                   maxDifficultyMultiplier(3.0f), minDifficultyMultiplier(0.5f),
                                   learningRate(0.1f), explorationFactor(0.05f) {}
        } difficultyParams;
        
        // Analytics and feedback
        struct AnalyticsData {
            std::vector<std::pair<float, float>> difficultyHistory; // Time vs Difficulty
            std::vector<std::pair<float, float>> performanceHistory; // Time vs Performance
            std::vector<std::string> adjustmentLog; // Log of all difficulty adjustments
            float totalPlayTime;         // Total play time tracked
            int totalAdjustments;        // Total difficulty adjustments made
            float averagePerformance;    // Average performance across sessions
            
            // Constructor
            AnalyticsData() : totalPlayTime(0.0f), totalAdjustments(0), averagePerformance(50.0f) {}
        } analytics;
        
        // Core methods
        void updatePlayerPerformance(float deltaTime);
        void calculatePerformanceScore();
        void adjustDifficulty();
        void updateAIBehavior();
        void logAdjustment(const std::string& reason);
        void updateAnalytics();
        
        // Utility methods
        float calculateSkillRating();
        float calculateAccuracy();
        float calculateSurvivalTrend();
        float calculateScoreEfficiency();
        DifficultyLevel determineDifficultyLevel(float multiplier);
        std::string getDifficultyName(DifficultyLevel level);
        
        // Constructor
        AdaptiveDifficultySystem() {}
    } adaptiveDifficulty;
    
    // Game state
    GameState currentState;
    bool running;
    int score;
    int lives;
    float timeRemaining;
    int level;
    float difficultyMultiplier;
    
    // Timing
    Uint32 lastEnemySpawn;
    Uint32 lastPowerupSpawn;
    Uint32 lastFrameTime;
    Uint32 lastStarfieldUpdate;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    
    // High scores
    std::vector<std::pair<std::string, int>> highScores;
    
    // Game objects
    struct GameObject {
        float x, y;
        float width, height;
        SDL_Color color;
        float velocityX, velocityY;
        float rotation;
        float scale;
        float alpha;
        bool active;
    };
    
    struct Player : public GameObject {
        bool shieldActive;
        float shieldTime;
        float speedMultiplier;
        int weaponLevel;
        float weaponCooldown;
    } player;
    
    struct Enemy : public GameObject {
        EnemyType type;
        int health;
        float shootCooldown;
        bool canShoot;
    };
    
    struct PowerUp : public GameObject {
        PowerUpType type;
        float pulseTime;
    };
    
    struct Particle : public GameObject {
        float lifetime;
        float maxLifetime;
    };
    
    struct Projectile : public GameObject {
        bool fromPlayer;
        float damage;
    };
    
    std::vector<Enemy> enemies;
    std::vector<PowerUp> powerups;
    std::vector<Particle> particles;
    std::vector<Projectile> projectiles;
    
    // Visual effects
    struct VisualEffect {
        float x, y;
        float radius;
        SDL_Color color;
        float lifetime;
        float maxLifetime;
        std::string type;
        Uint8 alpha;
    };
    
    std::vector<VisualEffect> visualEffects;
    
    // Input handling
    struct InputState {
        bool left, right, up, down;
        bool space, escape, enter, r;
        bool mouseLeft, mouseRight;
        int mouseX, mouseY;
    } input;
    
    // Sound effects
    Mix_Chunk* soundExplosion;
    Mix_Chunk* soundPowerup;
    Mix_Chunk* soundShoot;
    Mix_Chunk* soundHit;
    Mix_Music* backgroundMusic;
    
    // UI Elements
    struct Button {
        std::string text;
        int x, y, width, height;
        SDL_Color color;
        SDL_Color hoverColor;
        bool hovered;
        bool clicked;
    };
    
    std::vector<Button> menuButtons;
    
public:
    Game();
    ~Game();
    
    bool init();
    void run();
    void handleEvents();
    void update(float deltaTime);
    void updateGame(float deltaTime);
    void render();
    void renderMenu();
    void renderGame();
    void renderGameOver();
    void renderHighScores();
    void renderPauseOverlay();
    
    // Game mechanics
    void spawnEnemy();
    void spawnPowerup();
    void createExplosion(float x, float y, int size = 1);
    void createShieldEffect(float x, float y);
    void createWeaponBurst(float x, float y);
    void checkCollisions();
    void updateProjectiles(float deltaTime);
    void updateEnemies(float deltaTime);
    void updatePowerups(float deltaTime);
    void updateParticles(float deltaTime);
    void updateVisualEffects(float deltaTime);
    void updateStarfield();
    
    // Player actions
    void playerShoot();
    void activateShield();
    void applyPowerUp(PowerUpType type);
    
    // Game state management
    void resetGame();
    void startGame();
    void pauseGame();
    void resumeGame();
    void gameOver();
    void saveHighScore(const std::string& name);
    void loadHighScores();
    void updateHighScores();
    
    // Utility functions
    int getRandomInt(int min, int max);
    float getRandomFloat(float min, float max);
    bool checkCollision(const GameObject& a, const GameObject& b);
    bool checkCircleCollision(float x1, float y1, float r1, float x2, float y2, float r2);
    void drawText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* font = nullptr);
    void drawGlowingText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* font = nullptr);
    void drawButton(const Button& button);
    void createBackgroundTexture();
    void createStarfieldTexture();
    void loadSounds();
    void playSound(Mix_Chunk* sound);
    void drawHologramEffect(const std::string& text, int x, int y, SDL_Color color);
    void drawGridBackground();
    void drawRadar();
    void drawHUD();
    
    // Menu system
    void initMenu();
    void updateMenu(float deltaTime);
    void handleMenuInput();
    Button* getClickedButton();
    
    // Cleanup
    void cleanup();
};

#endif // GAME_H