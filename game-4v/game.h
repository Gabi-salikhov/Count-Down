#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_image.h>

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>


#include <chrono>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

// Game states
enum GameState {
    STATE_MENU,
    STATE_PLAYING,
    STATE_PAUSED,
    STATE_GAME_OVER,
    STATE_HIGH_SCORES,
    STATE_PROJECT_SHOWCASE
};

// Menu sections
enum MenuSection { MENU_MAIN, MENU_AIR_CATEGORY, MENU_SOTA_CATEGORY, MENU_PROJECT_SHOWCASE };

// Power-up types
enum PowerUpType {
    POWERUP_SPEED,
    POWERUP_SHIELD,
    POWERUP_MULTIPLIER,
    POWERUP_TIME,
    POWERUP_WEAPON
};

// Tile types for world editing
enum TileType {
    TILE_EMPTY,
    TILE_WALL,
    TILE_PLATFORM,
    TILE_SPIKE,
    TILE_TELEPORTER,
    TILE_POWERUP_SPAWNER,
    TILE_ENEMY_SPAWNER,
    TILE_DECORATION,
    TILE_HAZARD,
    TILE_BONUS
};

// Editing modes
enum EditMode { EDIT_PLACE, ERASE, EYEDROPPER, MOVE, ROTATE, PAINT, FILL, MIRROR, PATTERN, SCULPT };

// Brush types for natural editing
enum BrushType {
    BRUSH_SINGLE,
    BRUSH_LINE,
    BRUSH_CIRCLE,
    BRUSH_SQUARE,
    BRUSH_SPIRAL,
    BRUSH_RANDOM,
    BRUSH_GRADIENT,
    BRUSH_WAVE
};

// Editing styles for creative expression
enum EditStyle {
    STYLE_NATURAL,
    STYLE_TECHNO,
    STYLE_ORGANIC,
    STYLE_GEOMETRIC,
    STYLE_CHAOTIC,
    STYLE_HARMONIC
};

// Visual effect types for SOTA graphics
enum VisualEffectType {
    EFFECT_GLOW,
    EFFECT_BLUR,
    EFFECT_BLOOM,
    EFFECT_CHROMATIC_ABERRATION,
    EFFECT_MOTION_BLUR,
    EFFECT_DEPTH_OF_FIELD,
    EFFECT_COLOR_GRADING,
    EFFECT_WAVE_DISTORTION,
    EFFECT_RIPPLE,
    EFFECT_VORTEX,
    EFFECT_LIGHTNING,
    EFFECT_PLASMA,
    EFFECT_HOLOGRAM,
    EFFECT_NEON,
    EFFECT_FOG,
    EFFECT_PARTICLE_EXPLOSION,
    EFFECT_TRAIL,
    EFFECT_SHOCKWAVE,
    EFFECT_GRAVITY_WARP,
    EFFECT_DIMENSIONAL_RIFT
};

// Shader types for advanced rendering
enum ShaderType {
    SHADER_STANDARD,
    SHADER_GLOW,
    SHADER_BLUR,
    SHADER_BLOOM,
    SHADER_CHROMATIC_ABERRATION,
    SHADER_POST_PROCESS,
    SHADER_WATER,
    SHADER_FIRE,
    SHADER_PLASMA,
    SHADER_HOLOGRAM,
    SHADER_NEON,
    SHADER_FOG,
    SHADER_CUSTOM
};

// Render quality levels
enum RenderQuality {
    QUALITY_LOW,
    QUALITY_MEDIUM,
    QUALITY_HIGH,
    QUALITY_ULTRA,
    QUALITY_SOTA
};

// Texture filtering modes
enum TextureFilter {
    FILTER_NEAREST,
    FILTER_LINEAR,
    FILTER_BILINEAR,
    FILTER_TRILINEAR,
    FILTER_ANISOTROPIC
};

// Enemy categories
enum EnemyCategory {
    CATEGORY_BASIC,
    CATEGORY_AIR,  // Artificial Intelligence Research
    CATEGORY_SOTA  // State-of-the-Art
};

// Enemy types
enum EnemyType {
    // Basic enemies
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_HEAVY,
    ENEMY_BOSS,

    // Tank-type enemies (high health and resistance)
    ENEMY_BATTLE_TANK,    // Standard battle tank
    ENEMY_HEAVY_CRUISER,  // Heavy armored cruiser
    ENEMY_FORTRESS,       // Fortress-like enemy
    ENEMY_ARMORED_DRONE,  // Armored drone unit
    ENEMY_SIEGE_ENGINE,   // Siege engine with high resistance

    // AIR category enemies (AI Research themed)
    ENEMY_NEURAL,      // Neural Network drone
    ENEMY_PREDICTIVE,  // Predictive AI drone
    ENEMY_ADAPTIVE,    // Adaptive learning drone
    ENEMY_SWARM,       // Swarm intelligence drone
    ENEMY_QUANTUM,     // Quantum AI drone

    // SOTA category enemies (State-of-the-Art themed)
    ENEMY_CYBER,       // Cybernetic entity
    ENEMY_NANO,        // Nanite swarm
    ENEMY_PLASMA,      // Plasma construct
    ENEMY_GRAVITY,     // Gravity manipulator
    ENEMY_DIMENSIONAL  // Dimensional entity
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

    // World editing state
    bool editMode;
    bool showGrid;
    bool showCoordinates;
    int gridSize;
    std::vector<std::vector<int>> worldData;
    std::vector<std::vector<SDL_Color>> worldColors;
    int selectedTileType;
    int selectedColorIndex;

    // Enhanced editing features
    EditMode currentEditMode;
    BrushType currentBrushType;
    EditStyle currentEditStyle;
    float brushSize;
    float brushDensity;
    bool brushSmoothing;
    int brushPattern;
    std::vector<SDL_Color> palette;
    int selectedPaletteIndex;
    float editAnimationTime;
    bool showBrushPreview;
    bool showEditHints;
    std::string currentEditTool;
    std::vector<std::vector<int>> editHistory;
    int maxHistorySize;

    // Game state
    GameState currentState;
    MenuSection currentMenuSection;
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
        EnemyCategory category;
        int health;
        int maxHealth;
        float shootCooldown;
        bool canShoot;
        float aiPatternTimer;
        float specialAbilityCooldown;
        std::string description;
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
        bool p, s, t, w, e, d, h, b, g, c;
        bool mouseLeft, mouseRight;
        bool mouseMiddle;
        bool shift, ctrl, alt;
        int mouseX, mouseY;
        int mouseDeltaX, mouseDeltaY;
        bool mouseWheelUp, mouseWheelDown;
        bool editModeToggle;
        bool brushSizeUp, brushSizeDown;
        bool cycleTool, cycleBrush, cycleStyle;
        bool undoEdit, redoEdit;
        bool clearSelection, copySelection, pasteSelection;
        bool saveWorld, loadWorld;
        bool toggleHelp;
    } input;

    // Sound effects
    Mix_Chunk* soundExplosion;
    Mix_Chunk* soundPowerup;
    Mix_Chunk* soundShoot;
    Mix_Chunk* soundHit;
    Mix_Music* backgroundMusic;

    // SOTA Graphics Enhancement
    struct GraphicsSettings {
        RenderQuality quality;
        TextureFilter textureFilter;
        bool enableVSync;
        bool enablePostProcessing;
        bool enableShadows;
        bool enableLighting;
        bool enableParticles;
        bool enableEffects;
        int antiAliasing;
        int shadowQuality;
        int particleCount;
        float bloomIntensity;
        float glowIntensity;
        float motionBlurIntensity;
        float chromaticAberration;
        bool enableHDR;
        bool enableColorGrading;
        bool enableDepthOfField;
        bool enableAmbientOcclusion;
        float renderScale;
        int targetFPS;
    } graphicsSettings;

    struct Shader {
        ShaderType type;
        GLuint program;
        GLuint vertexShader;
        GLuint fragmentShader;
        std::map<std::string, GLint> uniforms;
        bool active;
        float intensity;
        std::vector<float> parameters;
    };

    struct RenderTexture {
        GLuint texture;
        GLuint framebuffer;
        int width;
        int height;
        bool dirty;
    };

    struct PostProcessEffect {
        VisualEffectType type;
        Shader shader;
        RenderTexture inputTexture;
        RenderTexture outputTexture;
        float intensity;
        float duration;
        bool enabled;
        std::vector<float> parameters;
    };

    std::vector<Shader> shaders;
    std::vector<RenderTexture> renderTextures;
    std::vector<PostProcessEffect> postProcessEffects;
    RenderTexture mainRenderTarget;
    RenderTexture depthBuffer;
    GLuint vertexArray;
    GLuint vertexBuffer;
    GLuint indexBuffer;
    bool useAdvancedGraphics;
    float frameTimeAccumulator;
    int frameCount;
    float currentFPS;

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
    void renderProjectShowcase();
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

    // Enemy actions
    void enemyShoot(Enemy& enemy);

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
    void drawGlowingText(const std::string& text, int x, int y, SDL_Color color,
                         TTF_Font* font = nullptr);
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
    void initAIRCategoryMenu();
    void initSOTACategoryMenu();
    void initProjectShowcaseMenu();
    void renderAIRCategoryMenu();
    void renderSOTACategoryMenu();
    void renderProjectShowcaseMenu();
    void navigateToMenuSection(MenuSection section);

    // Cleanup
    void cleanup();

    // World editing methods
    void initWorldEditor();
    void toggleEditMode();
    void handleWorldEditing(float deltaTime);
    void renderWorldEditor();
    void drawGrid();
    void drawTile(int x, int y, TileType type, SDL_Color color = {255, 255, 255, 255});
    void drawWorld();
    void drawEditingUI();
    void drawMousePreview();
    void saveWorld();
    void loadWorld();
    int getTileAt(int x, int y);
    void setTileAt(int x, int y, TileType type);
    void floodFill(int x, int y, TileType targetType, TileType replacementType);
    void snapToGrid(int& x, int& y);
    void showEditHelp();

    // Enhanced editing features
    void initEditingFeatures();
    void updateEditingFeatures(float deltaTime);
    void handleAdvancedEditing();
    void applyBrushEffect(int x, int y);
    void drawBrushPreview();
    void createBrushPattern(int centerX, int centerY);
    void applyEditStyle();
    void updatePalette();
    void drawPalette();
    void drawEditTools();
    void drawEditHints();
    void drawEditStylePreview();
    void saveEditState();
    void undoEdit();
    void redoEdit();
    void clearEditHistory();
    void cycleEditMode();
    void cycleBrushType();
    void cycleEditStyle();
    void adjustBrushSize(float delta);
    void toggleBrushSmoothing();
    void generateRandomPattern();
    void createSpiralPattern(int centerX, int centerY);
    void createWavePattern(int startX, int startY);
    void createGradientPattern(int startX, int startY);
    void mirrorTiles(bool horizontal, bool vertical);
    void rotateTiles(int centerX, int centerY, float angle);
    void sculptTerrain();
    void paintWithStyle(int x, int y);
    void createOrganicShape(int centerX, int centerY);
    void createGeometricPattern(int centerX, int centerY);
    void createTechnoPattern(int centerX, int centerY);
    void createChaoticPattern(int centerX, int centerY);
    void createHarmonicPattern(int centerX, int centerY);
    void saveWorldToFile();
    void loadWorldFromFile();
};

#endif  // GAME_H