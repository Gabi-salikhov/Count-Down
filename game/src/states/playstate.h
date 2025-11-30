#ifndef PLAYSTATE_H
#define PLAYSTATE_H

#include "../core/statemanager.h"
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include <memory>
#include <vector>
#include <random>

// Game object structures
struct GameObject {
    float x, y;
    float width, height;
    float velocityX, velocityY;
    float rotation;
    float scale;
    float alpha;
    bool active;
    SDL_Color color;
};

struct Player : public GameObject {
    bool shieldActive;
    float shieldTime;
    float speedMultiplier;
    int weaponLevel;
    float weaponCooldown;
    int lives;
    int score;
    float timeRemaining;
    int level;
    float difficultyMultiplier;
};

struct Enemy : public GameObject {
    int health;
    float shootCooldown;
    bool canShoot;
    int enemyType;
    float shootTimer;
    float aiTimer;
    float aiPattern;
};

struct PowerUp : public GameObject {
    int powerUpType;
    float pulseTime;
    float floatOffset;
    float floatSpeed;
};

struct Projectile : public GameObject {
    bool fromPlayer;
    float damage;
    float lifetime;
    float maxLifetime;
};

struct Particle : public GameObject {
    float lifetime;
    float maxLifetime;
    float velocityX, velocityY;
    float accelerationX, accelerationY;
    float size;
    SDL_Color startColor;
    SDL_Color endColor;
};

struct VisualEffect {
    float x, y;
    float radius;
    float maxRadius;
    SDL_Color color;
    float lifetime;
    float maxLifetime;
    std::string type;
    float intensity;
    float pulseSpeed;
};

struct Star {
    float x, y;
    float z;
    float speed;
    float brightness;
    float twinkle;
    float twinkleSpeed;
};

class PlayState : public GameState {
private:
    // Game objects
    Player player;
    std::vector<Enemy> enemies;
    std::vector<PowerUp> powerups;
    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    std::vector<VisualEffect> visualEffects;
    std::vector<Star> stars;
    
    // Game state
    bool gameRunning;
    bool gamePaused;
    bool gameOver;
    bool levelComplete;
    
    // Timing
    Uint32 lastEnemySpawn;
    Uint32 lastPowerupSpawn;
    Uint32 lastStarfieldUpdate;
    Uint32 lastDifficultyUpdate;
    float gameTime;
    float levelTime;
    
    // Random number generator
    std::random_device rd;
    std::mt19937 gen;
    
    // UI Elements
    std::unique_ptr<UIElement> hudPanel;
    std::unique_ptr<UILabel> scoreLabel;
    std::unique_ptr<UILabel> livesLabel;
    std::unique_ptr<UILabel> levelLabel;
    std::unique_ptr<UILabel> timeLabel;
    std::unique_ptr<UILabel> weaponLabel;
    std::unique_ptr<UIElement> radarPanel;
    std::unique_ptr<UIElement> shieldIndicator;
    std::unique_ptr<UIElement> pauseButton;
    std::unique_ptr<UIElement> miniMap;
    
    // Visual effects
    float screenShakeIntensity;
    float screenShakeDuration;
    float screenShakeTimer;
    float vignetteIntensity;
    float scanlineOffset;
    
    // Input handling
    bool handlePlayerInput();
    bool handleGameInput();
    
    // Game mechanics
    void spawnEnemy();
    void spawnPowerup();
    void updatePlayer(float deltaTime);
    void updateEnemies(float deltaTime);
    void updatePowerups(float deltaTime);
    void updateProjectiles(float deltaTime);
    void updateParticles(float deltaTime);
    void updateVisualEffects(float deltaTime);
    void updateStarfield(float deltaTime);
    void updateDifficulty(float deltaTime);
    
    // Collision detection
    bool checkCollision(const GameObject& a, const GameObject& b);
    bool checkCircleCollision(float x1, float y1, float r1, float x2, float y2, float r2);
    void checkCollisions();
    
    // Visual effects
    void createExplosion(float x, float y, int size = 1);
    void createShieldEffect(float x, float y);
    void createWeaponBurst(float x, float y);
    void createPowerupEffect(float x, float y, int type);
    void createScreenShake(float intensity, float duration);
    void createVignetteEffect(float intensity);
    
    // Rendering
    void drawBackground();
    void drawStarfield();
    void drawGridBackground();
    void drawGameObjects();
    void drawVisualEffects();
    void drawParticles();
    void drawProjectiles();
    void drawRadar();
    void drawHUD();
    void drawScreenEffects();
    
    // UI management
    void createHUD();
    void updateHUD();
    void handleHUDEvents(const SDL_Event& event);
    
    // Game state management
    void startGame();
    void pauseGame();
    void resumeGame();
    void endGame();
    void resetGame();
    void nextLevel();
    
    // Score and progression
    void updateScore(int points);
    void updateLevel();
    void updateDifficulty();
    
    // Input mapping
    void setupInputMapping();
    
    // Configuration
    void loadGameConfiguration();
    void saveGameConfiguration();
    
    // Debug
    void renderDebugInfo();
    void printGameStats();
    
public:
    PlayState(App* app, GameStateManager* stateManager);
    ~PlayState();
    
    bool init() override;
    void cleanup() override;
    
    void update(float deltaTime) override;
    void render() override;
    void handleEvent(const SDL_Event& event) override;
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    
    // Game mechanics
    void playerShoot();
    void activateShield();
    void applyPowerUp(int type);
    void enemyShoot(Enemy& enemy);
    
    // State transitions
    void transitionToPauseState();
    void transitionToGameOverState();
    void transitionToHighScoresState();
    
    // Accessors
    const Player& getPlayer() const { return player; }
    const std::vector<Enemy>& getEnemies() const { return enemies; }
    const std::vector<PowerUp>& getPowerups() const { return powerups; }
    const std::vector<Projectile>& getProjectiles() const { return projectiles; }
    const std::vector<Particle>& getParticles() const { return particles; }
    
    // Mutators
    void setPlayerPosition(float x, float y);
    void addEnemy(const Enemy& enemy);
    void addPowerup(const PowerUp& powerup);
    void addProjectile(const Projectile& projectile);
    void addParticle(const Particle& particle);
    void addVisualEffect(const VisualEffect& effect);
    
    // Configuration
    void setDifficultyMultiplier(float multiplier);
    void setLevel(int level);
    void setTimeRemaining(float time);
    
    // Debug helpers
    void spawnTestEnemy(float x, float y, int type);
    void spawnTestPowerup(float x, float y, int type);
    void enableGodMode();
    void disableGodMode();
    void setMaxLives(int lives);
    
private:
    bool godMode;
    int testSpawnCount;
};

#endif // PLAYSTATE_H