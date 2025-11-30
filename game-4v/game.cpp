#include "game.h"
#include <algorithm>
#include <fstream>
#include <sstream>

Game::Game()
    : window(nullptr), renderer(nullptr), font(nullptr), largeFont(nullptr),
      backgroundTexture(nullptr), starfieldTexture(nullptr),
      currentState(STATE_MENU), currentMenuSection(MENU_MAIN), running(true), score(0), lives(3),
      timeRemaining(120.0f), level(1), difficultyMultiplier(1.0f),
      lastEnemySpawn(0), lastPowerupSpawn(0), lastFrameTime(0),
      lastStarfieldUpdate(0), gen(rd()),
      editMode(false), showGrid(true), showCoordinates(false), gridSize(50),
      selectedTileType(TILE_EMPTY), selectedColorIndex(0),
      currentEditMode(EDIT_PLACE), currentBrushType(BRUSH_SINGLE), currentEditStyle(STYLE_NATURAL),
      brushSize(1.0f), brushDensity(1.0f), brushSmoothing(true), brushPattern(0),
      selectedPaletteIndex(0), editAnimationTime(0.0f), showBrushPreview(true),
      showEditHints(true), currentEditTool("PLACE"), maxHistorySize(50) {
    
    // Initialize player
    player.x = 575.0f;
    player.y = 700.0f;
    player.width = 50.0f;
    player.height = 30.0f;
    player.color = {0, 255, 255, 255}; // Cyan
    player.velocityX = 0.0f;
    player.velocityY = 0.0f;
    player.rotation = 0.0f;
    player.scale = 1.0f;
    player.alpha = 255;
    player.active = true;
    player.shieldActive = false;
    player.shieldTime = 0.0f;
    player.speedMultiplier = 1.0f;
    player.weaponLevel = 1;
    player.weaponCooldown = 0.0f;
    
    // Initialize input state
    memset(&input, 0, sizeof(input));
    
    // Initialize high scores
    loadHighScores();
    
    // Initialize menu
    initMenu();
    
    // Initialize editing features
    initEditingFeatures();
}

Game::~Game() {
    cleanup();
}

bool Game::init() {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        SDL_Log("SDL could not initialize! SDL_Error: %s", SDL_GetError());
        return false;
    }
    
    // Create window
    window = SDL_CreateWindow("Futures Countdown",
                              SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED,
                              1200, 800,
                              SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (window == nullptr) {
        SDL_Log("Window could not be created! SDL_Error: %s", SDL_GetError());
        return false;
    }
    
    // Create renderer
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (renderer == nullptr) {
        SDL_Log("Renderer could not be created! SDL_Error: %s", SDL_GetError());
        return false;
    }
    
    // Initialize SDL_ttf
    if (TTF_Init() == -1) {
        SDL_Log("SDL_ttf could not initialize! SDL_ttf Error: %s", TTF_GetError());
        return false;
    }
    
    // Initialize SDL_mixer
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        SDL_Log("SDL_mixer could not initialize! Mix_Error: %s", Mix_GetError());
    }
    
    // Load fonts - try multiple fallback fonts
    const char* fontPaths[] = {
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",
        "/usr/share/imlib2/data/fonts/cinema.ttf",
        "/usr/share/imlib2/data/fonts/notepad.ttf",
        nullptr
    };
    
    font = nullptr;
    largeFont = nullptr;
    for (int i = 0; fontPaths[i] != nullptr; i++) {
        if (font == nullptr) {
            font = TTF_OpenFont(fontPaths[i], 24);
        }
        if (largeFont == nullptr) {
            largeFont = TTF_OpenFont(fontPaths[i], 48);
        }
        if (font != nullptr && largeFont != nullptr) {
            SDL_Log("Loaded fonts from: %s", fontPaths[i]);
            break;
        }
    }
    
    if (font == nullptr) {
        SDL_Log("Failed to load font! SDL_ttf Error: %s", TTF_GetError());
        SDL_Log("Text rendering will be disabled");
    }
    
    // Create textures
    createBackgroundTexture();
    createStarfieldTexture();
    
    // Load sounds
    loadSounds();
    
    // Initialize timing
    lastFrameTime = SDL_GetTicks();
    
    return true;
}

void Game::initWorldEditor() {
    // Initialize world data grid
    int worldWidth = 1960 / gridSize;
    int worldHeight = 1080 / gridSize;
    
    worldData.clear();
    worldColors.clear();
    
    for (int y = 0; y < worldHeight; y++) {
        std::vector<int> row;
        std::vector<SDL_Color> colorRow;
        for (int x = 0; x < worldWidth; x++) {
            row.push_back(TILE_EMPTY);
            colorRow.push_back({0, 0, 0, 0});
        }
        worldData.push_back(row);
        worldColors.push_back(colorRow);
    }
    
    // Create a simple default level
    for (int x = 0; x < worldWidth; x++) {
        worldData[worldHeight - 1][x] = TILE_WALL;
        worldColors[worldHeight - 1][x] = {100, 100, 100, 255};
    }
    
    // Add some platforms
    for (int x = 5; x < 15; x++) {
        worldData[worldHeight - 5][x] = TILE_PLATFORM;
        worldColors[worldHeight - 5][x] = {150, 75, 0, 255};
    }
    
    for (int x = 25; x < 35; x++) {
        worldData[worldHeight - 8][x] = TILE_PLATFORM;
        worldColors[worldHeight - 8][x] = {150, 75, 0, 255};
    }
}

void Game::initEditingFeatures() {
    // Initialize editing features
    currentEditMode = EDIT_PLACE;
    currentBrushType = BRUSH_SINGLE;
    currentEditStyle = STYLE_NATURAL;
    brushSize = 1.0f;
    brushDensity = 1.0f;
    brushSmoothing = true;
    brushPattern = 0;
    selectedPaletteIndex = 0;
    editAnimationTime = 0.0f;
    showBrushPreview = true;
    showEditHints = true;
    currentEditTool = "PLACE";
    editHistory.clear();
    maxHistorySize = 50;
    
    // Initialize color palette
    palette.clear();
    palette.push_back({255, 255, 255, 255}); // White
    palette.push_back({100, 100, 100, 255}); // Gray
    palette.push_back({150, 75, 0, 255});    // Brown
    palette.push_back({255, 0, 0, 255});     // Red
    palette.push_back({0, 255, 0, 255});     // Green
    palette.push_back({0, 0, 255, 255});     // Blue
    palette.push_back({255, 255, 0, 255});   // Yellow
    palette.push_back({255, 0, 255, 255});   // Magenta
    palette.push_back({0, 255, 255, 255});   // Cyan
    palette.push_back({255, 165, 0, 255});   // Orange
    
    // Save initial state to history
    saveEditState();
}

void Game::toggleEditMode() {
    editMode = !editMode;
    if (editMode) {
        currentState = STATE_PLAYING; // Keep the game running but enable editing
        initWorldEditor();
    } else {
        // Exit edit mode
        editMode = false;
    }
}

void Game::handleWorldEditing(float deltaTime) {
    if (!editMode) return;
    
    // Update edit animation time
    editAnimationTime += deltaTime;
    
    // Handle mouse input for tile placement
    if (input.mouseLeft) {
        int gridX = input.mouseX / gridSize;
        int gridY = input.mouseY / gridSize;
        
        if (gridX >= 0 && gridX < worldData[0].size() && gridY >= 0 && gridY < worldData.size()) {
            // Apply brush effects based on current brush type
            switch (currentBrushType) {
                case BRUSH_SINGLE:
                    setTileAt(gridX, gridY, static_cast<TileType>(selectedTileType));
                    break;
                case BRUSH_LINE:
                    // Create line from last position to current
                    break;
                case BRUSH_CIRCLE:
                    createBrushPattern(gridX, gridY);
                    break;
                case BRUSH_SQUARE:
                    // Create square pattern
                    break;
                case BRUSH_SPIRAL:
                    createSpiralPattern(gridX, gridY);
                    break;
                case BRUSH_RANDOM:
                    generateRandomPattern();
                    break;
                case BRUSH_GRADIENT:
                    createGradientPattern(gridX, gridY);
                    break;
                case BRUSH_WAVE:
                    createWavePattern(gridX, gridY);
                    break;
            }
        }
    }
    
    // Handle keyboard shortcuts for tile selection
    if (input.r) { // R key for wall
        selectedTileType = TILE_WALL;
    } else if (input.p) { // P key for platform
        selectedTileType = TILE_PLATFORM;
    } else if (input.s) { // S key for spike
        selectedTileType = TILE_SPIKE;
    } else if (input.t) { // T key for teleporter
        selectedTileType = TILE_TELEPORTER;
    } else if (input.w) { // W key for powerup spawner
        selectedTileType = TILE_POWERUP_SPAWNER;
    } else if (input.e) { // E key for enemy spawner
        selectedTileType = TILE_ENEMY_SPAWNER;
    } else if (input.d) { // D key for decoration
        selectedTileType = TILE_DECORATION;
    } else if (input.h) { // H key for hazard
        selectedTileType = TILE_HAZARD;
    } else if (input.b) { // B key for bonus
        selectedTileType = TILE_BONUS;
    } else if (input.g) { // G key to toggle grid
        showGrid = !showGrid;
    } else if (input.c) { // C key to toggle coordinates
        showCoordinates = !showCoordinates;
    }
}

void Game::run() {
    if (!init()) {
        return;
    }
    
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastFrameTime) / 1000.0f;
        lastFrameTime = currentTime;
        
        handleEvents();
        update(deltaTime);
        render();
    }
}

void Game::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                running = false;
                break;
                
            case SDL_KEYDOWN:
                switch (event.key.keysym.sym) {
                    case SDLK_LEFT: input.left = true; break;
                    case SDLK_RIGHT: input.right = true; break;
                    case SDLK_UP: input.up = true; break;
                    case SDLK_DOWN: input.down = true; break;
                    case SDLK_SPACE: input.space = true; break;
                    case SDLK_ESCAPE: input.escape = true; break;
                    case SDLK_RETURN: input.enter = true; break;
                    case SDLK_r: input.r = true; break;
                    case SDLK_p: input.p = true; break;
                    case SDLK_s: input.s = true; break;
                    case SDLK_t: input.t = true; break;
                    case SDLK_w: input.w = true; break;
                    case SDLK_e: input.e = true; break;
                    case SDLK_d: input.d = true; break;
                    case SDLK_h: input.h = true; break;
                    case SDLK_b: input.b = true; break;
                    case SDLK_g: input.g = true; break;
                    case SDLK_c: input.c = true; break;
                    case SDLK_LSHIFT: input.shift = true; break;
                    case SDLK_RSHIFT: input.shift = true; break;
                    case SDLK_LCTRL: input.ctrl = true; break;
                    case SDLK_RCTRL: input.ctrl = true; break;
                    case SDLK_LALT: input.alt = true; break;
                    case SDLK_RALT: input.alt = true; break;
                    case SDLK_TAB: input.cycleTool = true; break;
                    case SDLK_z: input.undoEdit = true; break;
                    case SDLK_y: input.redoEdit = true; break;
                    case SDLK_DELETE: input.clearSelection = true; break;
                    case SDLK_INSERT: input.copySelection = true; break;
                    case SDLK_v: input.pasteSelection = true; break;
                    case SDLK_F1: input.toggleHelp = true; break;
                    case SDLK_F2: input.saveWorld = true; break;
                    case SDLK_F3: input.loadWorld = true; break;
                    case SDLK_F4: input.editModeToggle = true; break;
                    case SDLK_EQUALS:
                    case SDLK_PLUS: input.brushSizeUp = true; break;
                    case SDLK_MINUS: input.brushSizeDown = true; break;
                }
                break;
                
            case SDL_KEYUP:
                switch (event.key.keysym.sym) {
                    case SDLK_LEFT: input.left = false; break;
                    case SDLK_RIGHT: input.right = false; break;
                    case SDLK_UP: input.up = false; break;
                    case SDLK_DOWN: input.down = false; break;
                    case SDLK_SPACE: input.space = false; break;
                    case SDLK_ESCAPE: input.escape = false; break;
                    case SDLK_RETURN: input.enter = false; break;
                    case SDLK_r: input.r = false; break;
                    case SDLK_p: input.p = false; break;
                    case SDLK_s: input.s = false; break;
                    case SDLK_t: input.t = false; break;
                    case SDLK_w: input.w = false; break;
                    case SDLK_e: input.e = false; break;
                    case SDLK_d: input.d = false; break;
                    case SDLK_h: input.h = false; break;
                    case SDLK_b: input.b = false; break;
                    case SDLK_g: input.g = false; break;
                    case SDLK_c: input.c = false; break;
                    case SDLK_LSHIFT: input.shift = false; break;
                    case SDLK_RSHIFT: input.shift = false; break;
                    case SDLK_LCTRL: input.ctrl = false; break;
                    case SDLK_RCTRL: input.ctrl = false; break;
                    case SDLK_LALT: input.alt = false; break;
                    case SDLK_RALT: input.alt = false; break;
                    case SDLK_TAB: input.cycleTool = false; break;
                    case SDLK_z: input.undoEdit = false; break;
                    case SDLK_y: input.redoEdit = false; break;
                    case SDLK_DELETE: input.clearSelection = false; break;
                    case SDLK_INSERT: input.copySelection = false; break;
                    case SDLK_v: input.pasteSelection = false; break;
                    case SDLK_F1: input.toggleHelp = false; break;
                    case SDLK_F2: input.saveWorld = false; break;
                    case SDLK_F3: input.loadWorld = false; break;
                    case SDLK_F4: input.editModeToggle = false; break;
                    case SDLK_EQUALS:
                    case SDLK_PLUS: input.brushSizeUp = false; break;
                    case SDLK_MINUS: input.brushSizeDown = false; break;
                }
                break;
                
            case SDL_MOUSEMOTION:
                input.mouseX = event.motion.x;
                input.mouseY = event.motion.y;
                input.mouseDeltaX = event.motion.xrel;
                input.mouseDeltaY = event.motion.yrel;
                break;
                
            case SDL_MOUSEWHEEL:
                if (event.wheel.y > 0) {
                    input.mouseWheelUp = true;
                } else if (event.wheel.y < 0) {
                    input.mouseWheelDown = true;
                }
                break;
                
            case SDL_MOUSEBUTTONDOWN:
                if (event.button.button == SDL_BUTTON_LEFT) input.mouseLeft = true;
                if (event.button.button == SDL_BUTTON_RIGHT) input.mouseRight = true;
                break;
                
            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_LEFT) input.mouseLeft = false;
                if (event.button.button == SDL_BUTTON_RIGHT) input.mouseRight = false;
                break;
        }
    }
}

void Game::update(float deltaTime) {
    switch (currentState) {
        case STATE_MENU:
            updateMenu(deltaTime);
            break;
        case STATE_PLAYING:
            if (editMode) {
                handleWorldEditing(deltaTime);
                updateEditingFeatures(deltaTime);
            } else {
                updateGame(deltaTime);
            }
            break;
        case STATE_PAUSED:
            // Handle pause menu
            if (input.escape) {
                resumeGame();
            }
            break;
        case STATE_GAME_OVER:
            // Handle game over state
            if (input.r) {
                resetGame();
                startGame();
            }
            if (input.enter) {
                currentState = STATE_MENU;
                currentMenuSection = MENU_MAIN;
            }
            break;
        case STATE_HIGH_SCORES:
            // Handle high scores state
            if (input.escape || input.enter) {
                currentState = STATE_MENU;
                currentMenuSection = MENU_MAIN;
            }
            break;
        case STATE_PROJECT_SHOWCASE:
            // Handle project showcase state
            if (input.escape || input.enter) {
                currentState = STATE_MENU;
                currentMenuSection = MENU_MAIN;
            }
            break;
    }
    
    // Handle global editing shortcuts
    if (editMode) {
        handleAdvancedEditing();
    }
    
    // Handle edit mode toggle from F4 key
    if (input.editModeToggle) {
        toggleEditMode();
        input.editModeToggle = false;
    }
}

void Game::updateGame(float deltaTime) {
    // Update time remaining
    timeRemaining -= deltaTime;
    if (timeRemaining <= 0) {
        timeRemaining = 0;
        gameOver();
        return;
    }
    
    // Update level and difficulty
    level = static_cast<int>((120.0f - timeRemaining) / 20.0f) + 1;
    difficultyMultiplier = 1.0f + (level - 1) * 0.2f;
    
    // Update player movement
    float moveSpeed = 300.0f * player.speedMultiplier;
    if (input.left) player.velocityX = -moveSpeed;
    else if (input.right) player.velocityX = moveSpeed;
    else player.velocityX = 0;
    
    if (input.up) player.velocityY = -moveSpeed;
    else if (input.down) player.velocityY = moveSpeed;
    else player.velocityY = 0;
    
    // Update player position
    player.x += player.velocityX * deltaTime;
    player.y += player.velocityY * deltaTime;
    
    // Keep player in bounds
    if (player.x < 0) player.x = 0;
    if (player.x > 1150) player.x = 1150;
    if (player.y < 0) player.y = 0;
    if (player.y > 770) player.y = 770;
    
    // Update player rotation based on movement
    if (player.velocityX != 0 || player.velocityY != 0) {
        player.rotation = atan2(player.velocityY, player.velocityX) * 180.0f / M_PI;
    }
    
    // Update shield
    if (player.shieldActive) {
        player.shieldTime -= deltaTime;
        if (player.shieldTime <= 0) {
            player.shieldActive = false;
        }
    }
    
    // Update weapon cooldown
    if (player.weaponCooldown > 0) {
        player.weaponCooldown -= deltaTime;
    }
    
    // Player shooting
    if (input.space && player.weaponCooldown <= 0) {
        playerShoot();
    }
    
    // Spawn enemies
    Uint32 currentTime = SDL_GetTicks();
    float spawnRate = std::max(0.5f, 2.0f - difficultyMultiplier * 0.2f);
    if (currentTime - lastEnemySpawn > spawnRate * 1000) {
        spawnEnemy();
        lastEnemySpawn = currentTime;
    }
    
    // Spawn powerups
    if (currentTime - lastPowerupSpawn > 5000) { // Every 5 seconds
        spawnPowerup();
        lastPowerupSpawn = currentTime;
    }
    
    // Update game objects
    updateEnemies(deltaTime);
    updatePowerups(deltaTime);
    updateProjectiles(deltaTime);
    updateParticles(deltaTime);
    updateVisualEffects(deltaTime);
    updateStarfield();
    
    // Check collisions
    checkCollisions();
    
    // Pause game
    if (input.escape) {
        pauseGame();
    }
}

void Game::updateEnemies(float deltaTime) {
    for (auto& enemy : enemies) {
        if (!enemy.active) continue;
        
        // Update AI pattern timer
        enemy.aiPatternTimer += deltaTime;
        
        // Update position
        enemy.y += enemy.velocityY * deltaTime;
        
        // Enhanced AI movement patterns based on enemy type and category
        switch (enemy.category) {
            case CATEGORY_BASIC:
                // Basic movement patterns
                if (enemy.type == ENEMY_FAST) {
                    enemy.x += sin(enemy.y * 0.01f) * 100 * deltaTime;
                } else if (enemy.type == ENEMY_HEAVY) {
                    enemy.x += cos(enemy.y * 0.005f) * 50 * deltaTime;
                }
                break;
                
            case CATEGORY_AIR:
                // AI Research category - advanced movement patterns
                switch (enemy.type) {
                    case ENEMY_NEURAL:
                        // Neural Network - complex neural-like movement
                        enemy.x += sin(enemy.aiPatternTimer * 2) * cos(enemy.aiPatternTimer * 3) * 80 * deltaTime;
                        enemy.y += cos(enemy.aiPatternTimer * 1.5) * 60 * deltaTime;
                        break;
                        
                    case ENEMY_PREDICTIVE: {
                        // Predictive AI - anticipates player position
                        float predictedPlayerX = player.x + player.velocityX * 0.5f;
                        enemy.x += (predictedPlayerX - enemy.x) * 0.02f * deltaTime;
                        enemy.x += sin(enemy.aiPatternTimer * 4) * 60 * deltaTime;
                        break;
                    }
                        
                    case ENEMY_ADAPTIVE: {
                        // Adaptive Learning - adapts to player patterns
                        static float playerMovementHistory[10] = {0};
                        static int historyIndex = 0;
                        playerMovementHistory[historyIndex] = player.velocityX;
                        historyIndex = (historyIndex + 1) % 10;
                        
                        float avgPlayerMovement = 0;
                        for (int i = 0; i < 10; i++) {
                            avgPlayerMovement += playerMovementHistory[i];
                        }
                        avgPlayerMovement /= 10;
                        
                        enemy.x += avgPlayerMovement * 0.5f * deltaTime;
                        enemy.x += cos(enemy.aiPatternTimer * 2) * 70 * deltaTime;
                        break;
                    }
                        
                    case ENEMY_SWARM: {
                        // Swarm Intelligence - coordinated movement
                        float swarmCenterX = 0, swarmCenterY = 0;
                        int swarmCount = 0;
                        for (const auto& other : enemies) {
                            if (other.active && other.category == CATEGORY_AIR && other.type == ENEMY_SWARM && &other != &enemy) {
                                swarmCenterX += other.x;
                                swarmCenterY += other.y;
                                swarmCount++;
                            }
                        }
                        if (swarmCount > 0) {
                            swarmCenterX /= swarmCount;
                            swarmCenterY /= swarmCount;
                            enemy.x += (swarmCenterX - enemy.x) * 0.1f * deltaTime;
                            enemy.y += (swarmCenterY - enemy.y) * 0.1f * deltaTime;
                        }
                        enemy.x += sin(enemy.aiPatternTimer * 3 + enemy.x * 0.01f) * 90 * deltaTime;
                        break;
                    }
                        
                    case ENEMY_QUANTUM:
                        // Quantum AI - probabilistic movement
                        if (getRandomInt(1, 100) <= 5) { // 5% chance to quantum jump
                            enemy.x = getRandomInt(50, 1150);
                        }
                        enemy.x += sin(enemy.aiPatternTimer * 5) * 100 * deltaTime;
                        enemy.y += cos(enemy.aiPatternTimer * 7) * 80 * deltaTime;
                        break;
                }
                break;
                
            case CATEGORY_SOTA:
                // State-of-the-Art category - advanced tactical movement
                switch (enemy.type) {
                    case ENEMY_CYBER: {
                        // Cybernetic Entity - tactical positioning
                        float distanceToPlayer = sqrt((player.x - enemy.x) * (player.x - enemy.x) + (player.y - enemy.y) * (player.y - enemy.y));
                        if (distanceToPlayer > 200) {
                            // Move towards player
                            enemy.x += (player.x - enemy.x) * 0.03f * deltaTime;
                            enemy.y += (player.y - enemy.y) * 0.02f * deltaTime;
                        } else {
                            // Circle around player
                            float angle = atan2(enemy.y - player.y, enemy.x - player.x) + deltaTime * 2;
                            float radius = 180;
                            enemy.x = player.x + cos(angle) * radius;
                            enemy.y = player.y + sin(angle) * radius;
                        }
                        break;
                    }
                        
                    case ENEMY_NANO:
                        // Nanite Swarm - adaptive cloud movement
                        enemy.x += sin(enemy.aiPatternTimer * 4) * cos(enemy.aiPatternTimer * 2) * 120 * deltaTime;
                        enemy.y += cos(enemy.aiPatternTimer * 3) * sin(enemy.aiPatternTimer * 5) * 100 * deltaTime;
                        // Occasionally spread out
                        if (getRandomInt(1, 100) <= 2) {
                            enemy.x += getRandomFloat(-50, 50);
                            enemy.y += getRandomFloat(-30, 30);
                        }
                        break;
                        
                    case ENEMY_PLASMA:
                        // Plasma Construct - energy-based movement
                        enemy.x += sin(enemy.aiPatternTimer * 2.5) * 85 * deltaTime;
                        enemy.y += cos(enemy.aiPatternTimer * 1.8) * 75 * deltaTime;
                        // Pulsing size effect
                        enemy.scale = 1.0f + sin(enemy.aiPatternTimer * 4) * 0.2f;
                        break;
                        
                    case ENEMY_GRAVITY: {
                        // Gravity Manipulator - warps space around player
                        float gravDistance = sqrt((player.x - enemy.x) * (player.x - enemy.x) + (player.y - enemy.y) * (player.y - enemy.y));
                        if (gravDistance < 300) {
                            // Pull player towards enemy
                            float pullStrength = (300 - gravDistance) / 300 * 50;
                            player.x += (enemy.x - player.x) * pullStrength * deltaTime * 0.01f;
                            player.y += (enemy.y - player.y) * pullStrength * deltaTime * 0.01f;
                        }
                        enemy.x += cos(enemy.aiPatternTimer * 0.8) * 65 * deltaTime;
                        enemy.y += sin(enemy.aiPatternTimer * 0.6) * 55 * deltaTime;
                        break;
                    }
                        
                    case ENEMY_DIMENSIONAL:
                        // Dimensional Entity - phase shifting
                        if (enemy.aiPatternTimer > 3.0f) { // Phase every 3 seconds
                            enemy.x = getRandomInt(100, 1100);
                            enemy.y = getRandomInt(100, 600);
                            enemy.aiPatternTimer = 0;
                        }
                        enemy.x += sin(enemy.aiPatternTimer * 1.5) * 40 * deltaTime;
                        enemy.y += cos(enemy.aiPatternTimer * 1.2) * 35 * deltaTime;
                        break;
                }
                break;
        }
        
        // Keep enemies in bounds horizontally
        if (enemy.x < enemy.width/2) enemy.x = enemy.width/2;
        if (enemy.x > 1200 - enemy.width/2) enemy.x = 1200 - enemy.width/2;
        
        // Enemy shooting with enhanced patterns
        if (enemy.canShoot) {
            if (enemy.shootCooldown > 0) {
                enemy.shootCooldown -= deltaTime;
            } else {
                // Enhanced shooting patterns based on enemy type
                switch (enemy.category) {
                    case CATEGORY_BASIC:
                        // Basic shooting
                        if (enemy.type == ENEMY_HEAVY || enemy.type == ENEMY_BOSS) {
                            enemy.shootCooldown = 2.0f / difficultyMultiplier;
                        }
                        break;
                        
                    case CATEGORY_AIR:
                        // AI Research shooting patterns
                        switch (enemy.type) {
                            case ENEMY_NEURAL:
                                // Neural Network - spread shot
                                enemy.shootCooldown = 1.5f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_PREDICTIVE:
                                // Predictive AI - aimed shot
                                enemy.shootCooldown = 1.8f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_ADAPTIVE:
                                // Adaptive Learning - increasing fire rate
                                enemy.shootCooldown = std::max(0.5f, 2.0f - enemy.aiPatternTimer * 0.1f) / difficultyMultiplier;
                                break;
                                
                            case ENEMY_SWARM:
                                // Swarm Intelligence - coordinated fire
                                enemy.shootCooldown = 1.2f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_QUANTUM:
                                // Quantum AI - random burst fire
                                if (getRandomInt(1, 100) <= 30) {
                                    enemy.shootCooldown = 0.3f / difficultyMultiplier; // Burst fire
                                } else {
                                    enemy.shootCooldown = 2.5f / difficultyMultiplier;
                                }
                                break;
                        }
                        break;
                        
                    case CATEGORY_SOTA:
                        // State-of-the-Art shooting patterns
                        switch (enemy.type) {
                            case ENEMY_CYBER:
                                // Cybernetic Entity - precision shots
                                enemy.shootCooldown = 1.0f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_NANO:
                                // Nanite Swarm - cloud of projectiles
                                enemy.shootCooldown = 0.8f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_PLASMA:
                                // Plasma Construct - charged shots
                                enemy.shootCooldown = 2.2f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_GRAVITY:
                                // Gravity Manipulator - curved projectiles
                                enemy.shootCooldown = 1.6f / difficultyMultiplier;
                                break;
                                
                            case ENEMY_DIMENSIONAL:
                                // Dimensional Entity - phased projectiles
                                enemy.shootCooldown = 1.4f / difficultyMultiplier;
                                break;
                        }
                        break;
                }
                
                // Trigger enemy shooting
                if (enemy.shootCooldown <= 0) {
                    enemyShoot(enemy);
                }
            }
        }
        
        // Remove off-screen enemies
        if (enemy.y > 850) {
            enemy.active = false;
        }
    }
    
    // Clean up inactive enemies
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
        [](const Enemy& enemy) { return !enemy.active; }), enemies.end());
}

void Game::updatePowerups(float deltaTime) {
    for (auto& powerup : powerups) {
        if (!powerup.active) continue;
        
        // Update position
        powerup.y += powerup.velocityY * deltaTime;
        
        // Pulsing effect
        powerup.pulseTime += deltaTime * 5;
        powerup.scale = 1.0f + sin(powerup.pulseTime) * 0.2f;
        
        // Remove off-screen powerups
        if (powerup.y > 850) {
            powerup.active = false;
        }
    }
    
    // Clean up inactive powerups
    powerups.erase(std::remove_if(powerups.begin(), powerups.end(), 
        [](const PowerUp& powerup) { return !powerup.active; }), powerups.end());
}

void Game::updateProjectiles(float deltaTime) {
    for (auto& projectile : projectiles) {
        if (!projectile.active) continue;
        
        // Update position
        projectile.x += projectile.velocityX * deltaTime;
        projectile.y += projectile.velocityY * deltaTime;
        
        // Remove off-screen projectiles
        if (projectile.y < -50 || projectile.y > 850 || 
            projectile.x < -50 || projectile.x > 1250) {
            projectile.active = false;
        }
    }
    
    // Clean up inactive projectiles
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), 
        [](const Projectile& projectile) { return !projectile.active; }), projectiles.end());
}

void Game::updateParticles(float deltaTime) {
    for (auto& particle : particles) {
        if (!particle.active) continue;
        
        // Update position
        particle.x += particle.velocityX * deltaTime;
        particle.y += particle.velocityY * deltaTime;
        
        // Update lifetime
        particle.lifetime -= deltaTime;
        particle.alpha = static_cast<Uint8>(255 * (particle.lifetime / particle.maxLifetime));
        
        // Remove dead particles
        if (particle.lifetime <= 0) {
            particle.active = false;
        }
    }
    
    // Clean up inactive particles
    particles.erase(std::remove_if(particles.begin(), particles.end(), 
        [](const Particle& particle) { return !particle.active; }), particles.end());
}

void Game::updateVisualEffects(float deltaTime) {
    for (auto& effect : visualEffects) {
        effect.lifetime -= deltaTime;
        effect.radius += deltaTime * 50;
        effect.alpha = static_cast<Uint8>(255 * (effect.lifetime / effect.maxLifetime));
    }
    
    // Clean up expired effects
    visualEffects.erase(std::remove_if(visualEffects.begin(), visualEffects.end(), 
        [](const VisualEffect& effect) { return effect.lifetime <= 0; }), visualEffects.end());
}

void Game::updateStarfield() {
    Uint32 currentTime = SDL_GetTicks();
    if (currentTime - lastStarfieldUpdate > 100) { // Update every 100ms
        lastStarfieldUpdate = currentTime;
        
        // Add new stars
        for (int i = 0; i < 5; i++) {
            Particle star;
            star.x = getRandomFloat(0, 1200);
            star.y = -10;
            star.width = star.height = getRandomFloat(1, 3);
            star.color = {255, 255, 255, 255};
            star.velocityX = 0;
            star.velocityY = getRandomFloat(50, 150);
            star.lifetime = star.maxLifetime = 10.0f;
            star.active = true;
            particles.push_back(star);
        }
    }
}

void Game::updateMenu(float deltaTime) {
    // Update button hover states
    for (auto& button : menuButtons) {
        button.hovered = (input.mouseX >= button.x && input.mouseX <= button.x + button.width &&
                         input.mouseY >= button.y && input.mouseY <= button.y + button.height);
        
        if (button.hovered && input.mouseLeft) {
            button.clicked = true;
        }
    }
    
    // Handle button clicks
    Button* clickedButton = getClickedButton();
    if (clickedButton) {
        switch (currentMenuSection) {
            case MENU_MAIN:
                if (clickedButton->text == "PLAY") {
                    startGame();
                } else if (clickedButton->text == "WORLD EDITOR") {
                    toggleEditMode();
                } else if (clickedButton->text == "PROJECT SHOWCASE") {
                    currentState = STATE_PROJECT_SHOWCASE;
                } else if (clickedButton->text == "HIGH SCORES") {
                    currentState = STATE_HIGH_SCORES;
                } else if (clickedButton->text == "QUIT") {
                    running = false;
                }
                break;
                
            case MENU_AIR_CATEGORY:
                if (clickedButton->text == "← BACK") {
                    currentMenuSection = MENU_MAIN;
                    initMenu();
                }
                // AIR category enemy selection could be handled here
                break;
                
            case MENU_SOTA_CATEGORY:
                if (clickedButton->text == "← BACK") {
                    currentMenuSection = MENU_MAIN;
                    initMenu();
                }
                // SOTA category enemy selection could be handled here
                break;
                
            case MENU_PROJECT_SHOWCASE:
                if (clickedButton->text == "← BACK") {
                    currentState = STATE_MENU;
                    currentMenuSection = MENU_MAIN;
                    initMenu();
                }
                break;
        }
    }
}

void Game::render() {
    // Clear screen with dark space background
    SDL_SetRenderDrawColor(renderer, 5, 5, 15, 255);
    SDL_RenderClear(renderer);
    
    // Draw starfield
    if (starfieldTexture) {
        SDL_RenderCopy(renderer, starfieldTexture, nullptr, nullptr);
    }
    
    switch (currentState) {
        case STATE_MENU:
            renderMenu();
            break;
        case STATE_PLAYING:
            if (editMode) {
                renderWorldEditor();
            } else {
                renderGame();
            }
            break;
        case STATE_PAUSED:
            renderGame();
            renderPauseOverlay();
            break;
        case STATE_GAME_OVER:
            renderGame();
            renderGameOver();
            break;
        case STATE_HIGH_SCORES:
            renderHighScores();
            break;
        case STATE_PROJECT_SHOWCASE:
            renderProjectShowcase();
            break;
    }
    
    // Update screen
    SDL_RenderPresent(renderer);
}

void Game::renderMenu() {
    // Draw title with hologram effect
    drawHologramEffect("FUTURES COUNTDOWN", 300, 100, {0, 255, 255, 255});
    
    // Draw subtitle
    // drawGlowingText("2 Days Until The Event", 420, 180, {255, 255, 0, 255});
    
    // Draw menu based on current section
    switch (currentMenuSection) {
        case MENU_MAIN:
            // Draw main menu buttons
            for (const auto& button : menuButtons) {
                drawButton(button);
            }
            break;
            
        case MENU_AIR_CATEGORY:
            renderAIRCategoryMenu();
            break;
            
        case MENU_SOTA_CATEGORY:
            renderSOTACategoryMenu();
            break;
            
        case MENU_PROJECT_SHOWCASE:
            // This is handled by renderProjectShowcase()
            break;
    }
    
    // Draw decorative elements
    drawGridBackground();
}

void Game::renderAIRCategoryMenu() {
    // Draw category title
    drawHologramEffect("AIR CATEGORY", 400, 80, {0, 255, 255, 255});
    drawGlowingText("Artificial Intelligence Research Enemies", 320, 140, {255, 255, 255, 255});
    
    // Draw category description
    drawText("Advanced AI systems with neural networks and quantum processing", 250, 170, {200, 200, 200, 255});
    
    // Draw menu buttons
    for (const auto& button : menuButtons) {
        drawButton(button);
    }
    
    // Draw enemy type information
    drawText("Available Enemy Types:", 200, 180, {255, 255, 255, 255});
    drawText("• Neural Network: Complex pattern recognition", 220, 680, {255, 0, 128, 255});
    drawText("• Predictive AI: Movement prediction algorithms", 220, 710, {255, 192, 203, 255});
    drawText("• Adaptive Learning: Combat pattern adaptation", 220, 740, {128, 255, 128, 255});
}

void Game::renderSOTACategoryMenu() {
    // Draw category title
    drawHologramEffect("SOTA CATEGORY", 400, 80, {255, 0, 255, 255});
    drawGlowingText("State-of-the-Art Technology Enemies", 300, 140, {255, 255, 255, 255});
    
    // Draw category description
    drawText("Cutting-edge technology with advanced capabilities", 250, 170, {200, 200, 200, 255});
    
    // Draw menu buttons
    for (const auto& button : menuButtons) {
        drawButton(button);
    }
    
    // Draw enemy type information
    drawText("Available Enemy Types:", 200, 180, {255, 255, 255, 255});
    drawText("• Cybernetic Entity: Tactical combat AI", 720, 680, {0, 255, 0, 255});
    drawText("• Nanite Swarm: Self-replicating micro machines", 720, 710, {0, 255, 255, 255});
    drawText("• Plasma Construct: Energy-based lifeform", 720, 740, {255, 100, 255, 255});
}

void Game::renderGame() {
    // Draw grid background
    drawGridBackground();
    
    // Draw radar
    drawRadar();
    
    // Draw visual effects
    for (const auto& effect : visualEffects) {
        SDL_SetRenderDrawColor(renderer, effect.color.r, effect.color.g, effect.color.b, effect.alpha);
        // Draw circles using lines (since SDL_RenderDrawCircle might not be available)
        for (int i = 0; i < 3; i++) {
            float radius = effect.radius - i * 10;
            if (radius > 0) {
                // Draw a circle using lines
                int centerX = static_cast<int>(effect.x);
                int centerY = static_cast<int>(effect.y);
                int r = static_cast<int>(radius);
                
                for (int angle = 0; angle < 360; angle += 10) {
                    float rad = angle * M_PI / 180.0f;
                    int x1 = centerX + static_cast<int>(cos(rad) * r);
                    int y1 = centerY + static_cast<int>(sin(rad) * r);
                    int x2 = centerX + static_cast<int>(cos(rad) * (r + 1));
                    int y2 = centerY + static_cast<int>(sin(rad) * (r + 1));
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
            }
        }
    }
    
    // Draw particles
    for (const auto& particle : particles) {
        SDL_SetRenderDrawColor(renderer, particle.color.r, particle.color.g, particle.color.b, particle.alpha);
        SDL_Rect particleRect = {
            static_cast<int>(particle.x),
            static_cast<int>(particle.y),
            static_cast<int>(particle.width),
            static_cast<int>(particle.height)
        };
        SDL_RenderFillRect(renderer, &particleRect);
    }
    
    // Draw projectiles
    for (const auto& projectile : projectiles) {
        if (!projectile.active) continue;
        
        SDL_SetRenderDrawColor(renderer, projectile.color.r, projectile.color.g, projectile.color.b, projectile.alpha);
        
        if (projectile.fromPlayer) {
            // Player projectile - cyan energy bolt
            SDL_Rect projectileRect = {
                static_cast<int>(projectile.x - 2),
                static_cast<int>(projectile.y - 10),
                4,
                20
            };
            SDL_RenderFillRect(renderer, &projectileRect);
            
            // Glow effect
            SDL_SetRenderDrawColor(renderer, 0, 255, 255, 50);
            SDL_Rect glowRect = {
                static_cast<int>(projectile.x - 6),
                static_cast<int>(projectile.y - 14),
                12,
                28
            };
            SDL_RenderFillRect(renderer, &glowRect);
        } else {
            // Enemy projectile - red energy bolt
            SDL_Rect projectileRect = {
                static_cast<int>(projectile.x - 2),
                static_cast<int>(projectile.y - 5),
                4,
                10
            };
            SDL_RenderFillRect(renderer, &projectileRect);
        }
    }
    
    // Draw enemies
    for (const auto& enemy : enemies) {
        if (!enemy.active) continue;
        
        SDL_SetRenderDrawColor(renderer, enemy.color.r, enemy.color.g, enemy.color.b, enemy.alpha);
        
        // Draw enemy based on type
        SDL_Rect enemyRect;
        SDL_Point points[3];
        SDL_Point hexPoints[6];
        SDL_Point octagonPoints[8];
        SDL_Point starPoints[10];
        int centerX, centerY, radius;
        
        // Declare all possible variables at the start to avoid cross-initialization issues
        SDL_Rect turretRect, leftTrack, rightTrack;
        SDL_Rect core, base, cannon;
        
        switch (enemy.type) {
            // Basic enemies
            case ENEMY_BASIC:
                // Basic enemy - red square
                enemyRect = {
                    static_cast<int>(enemy.x),
                    static_cast<int>(enemy.y),
                    static_cast<int>(enemy.width),
                    static_cast<int>(enemy.height)
                };
                SDL_RenderFillRect(renderer, &enemyRect);
                break;
                
            case ENEMY_FAST:
                // Fast enemy - orange triangle
                points[0] = {static_cast<int>(enemy.x), static_cast<int>(enemy.y + enemy.height)};
                points[1] = {static_cast<int>(enemy.x - enemy.width/2), static_cast<int>(enemy.y)};
                points[2] = {static_cast<int>(enemy.x + enemy.width/2), static_cast<int>(enemy.y)};
                // Draw triangle using lines
                for (int i = 0; i < 3; i++) {
                    int next = (i + 1) % 3;
                    SDL_RenderDrawLine(renderer, points[i].x, points[i].y, points[next].x, points[next].y);
                }
                break;
                
            case ENEMY_HEAVY:
                // Heavy enemy - purple hexagon
                for (int i = 0; i < 6; i++) {
                    float angle = i * M_PI / 3;
                    hexPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * enemy.width/2),
                        static_cast<int>(enemy.y + sin(angle) * enemy.height/2)
                    };
                }
                // Draw hexagon using lines
                for (int i = 0; i < 6; i++) {
                    int next = (i + 1) % 6;
                    SDL_RenderDrawLine(renderer, hexPoints[i].x, hexPoints[i].y, hexPoints[next].x, hexPoints[next].y);
                }
                break;
                
            case ENEMY_BOSS:
                // Boss enemy - large red circle
                centerX = static_cast<int>(enemy.x);
                centerY = static_cast<int>(enemy.y);
                radius = static_cast<int>(enemy.width/2);
                
                for (int angle = 0; angle < 360; angle += 10) {
                    float rad = angle * M_PI / 180.0f;
                    int x1 = centerX + static_cast<int>(cos(rad) * radius);
                    int y1 = centerY + static_cast<int>(sin(rad) * radius);
                    int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                    int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
                break;
                
            // Tank-type enemies
            case ENEMY_BATTLE_TANK:
                // Battle tank - heavy armored rectangle with turret
                // Main body
                enemyRect = {
                    static_cast<int>(enemy.x - enemy.width/2),
                    static_cast<int>(enemy.y - enemy.height/2),
                    static_cast<int>(enemy.width),
                    static_cast<int>(enemy.height * 0.7f)
                };
                SDL_RenderFillRect(renderer, &enemyRect);
                
                // Turret
                SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
                turretRect = {
                    static_cast<int>(enemy.x - enemy.width/4),
                    static_cast<int>(enemy.y - enemy.height/2 - enemy.height/4),
                    static_cast<int>(enemy.width/2),
                    static_cast<int>(enemy.height/2)
                };
                SDL_RenderFillRect(renderer, &turretRect);
                
                // Tank tracks
                SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
                leftTrack = {
                    static_cast<int>(enemy.x - enemy.width/2 - 5),
                    static_cast<int>(enemy.y - enemy.height/2 + enemy.height * 0.1f),
                    5,
                    static_cast<int>(enemy.height * 0.5f)
                };
                rightTrack = {
                    static_cast<int>(enemy.x + enemy.width/2),
                    static_cast<int>(enemy.y - enemy.height/2 + enemy.height * 0.1f),
                    5,
                    static_cast<int>(enemy.height * 0.5f)
                };
                SDL_RenderFillRect(renderer, &leftTrack);
                SDL_RenderFillRect(renderer, &rightTrack);
                break;
                
            case ENEMY_HEAVY_CRUISER:
                // Heavy cruiser - large armored hexagon with reinforced design
                for (int i = 0; i < 6; i++) {
                    float angle = i * M_PI / 3;
                    float r = enemy.width/2 * (0.9f + 0.1f * sin(enemy.aiPatternTimer + i));
                    hexPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * r),
                        static_cast<int>(enemy.y + sin(angle) * r)
                    };
                }
                // Draw reinforced hexagon
                for (int i = 0; i < 6; i++) {
                    int next = (i + 1) % 6;
                    SDL_RenderDrawLine(renderer, hexPoints[i].x, hexPoints[i].y, hexPoints[next].x, hexPoints[next].y);
                }
                
                // Draw armor plates
                SDL_SetRenderDrawColor(renderer, 100, 100, 100, 200);
                for (int i = 0; i < 6; i++) {
                    float angle = i * M_PI / 3;
                    float r = enemy.width/3;
                    SDL_Rect plateRect = {
                        static_cast<int>(enemy.x + cos(angle) * r - 5),
                        static_cast<int>(enemy.y + sin(angle) * r - 5),
                        10, 10
                    };
                    SDL_RenderFillRect(renderer, &plateRect);
                }
                break;
                
            case ENEMY_FORTRESS:
                // Fortress - massive square structure with defensive elements
                // Main fortress body
                enemyRect = {
                    static_cast<int>(enemy.x - enemy.width/2),
                    static_cast<int>(enemy.y - enemy.height/2),
                    static_cast<int>(enemy.width),
                    static_cast<int>(enemy.height)
                };
                SDL_RenderFillRect(renderer, &enemyRect);
                
                // Corner turrets
                SDL_SetRenderDrawColor(renderer, 120, 120, 120, 255);
                for (int i = 0; i < 4; i++) {
                    float angle = i * M_PI / 2;
                    float turretX = enemy.x + cos(angle) * enemy.width/3;
                    float turretY = enemy.y + sin(angle) * enemy.height/3;
                    SDL_Rect turret = {
                        static_cast<int>(turretX - 5),
                        static_cast<int>(turretY - 5),
                        10, 10
                    };
                    SDL_RenderFillRect(renderer, &turret);
                }
                
                // Central core
                SDL_SetRenderDrawColor(renderer, 150, 0, 0, 255);
                core = {
                    static_cast<int>(enemy.x - enemy.width/6),
                    static_cast<int>(enemy.y - enemy.height/6),
                    static_cast<int>(enemy.width/3),
                    static_cast<int>(enemy.height/3)
                };
                SDL_RenderFillRect(renderer, &core);
                break;
                
            case ENEMY_ARMORED_DRONE:
                // Armored drone - reinforced octagon with energy shield
                for (int i = 0; i < 8; i++) {
                    float angle = i * M_PI / 4;
                    octagonPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * enemy.width/2),
                        static_cast<int>(enemy.y + sin(angle) * enemy.height/2)
                    };
                }
                // Draw reinforced octagon
                for (int i = 0; i < 8; i++) {
                    int next = (i + 1) % 8;
                    SDL_RenderDrawLine(renderer, octagonPoints[i].x, octagonPoints[i].y, octagonPoints[next].x, octagonPoints[next].y);
                }
                
                // Energy shield effect
                SDL_SetRenderDrawColor(renderer, 0, 150, 255, 100);
                for (int i = 0; i < 8; i++) {
                    float angle = i * M_PI / 4 + enemy.aiPatternTimer * 0.5f;
                    float shieldRadius = enemy.width/2 * (1.1f + 0.1f * sin(enemy.aiPatternTimer * 2 + i));
                    int shieldX = static_cast<int>(enemy.x + cos(angle) * shieldRadius);
                    int shieldY = static_cast<int>(enemy.y + sin(angle) * shieldRadius);
                    SDL_RenderDrawLine(renderer, static_cast<int>(enemy.x), static_cast<int>(enemy.y), shieldX, shieldY);
                }
                break;
                
            case ENEMY_SIEGE_ENGINE:
                // Siege engine - massive cannon-like structure
                // Main body
                enemyRect = {
                    static_cast<int>(enemy.x - enemy.width/2),
                    static_cast<int>(enemy.y - enemy.height/4),
                    static_cast<int>(enemy.width),
                    static_cast<int>(enemy.height/2)
                };
                SDL_RenderFillRect(renderer, &enemyRect);
                
                // Massive cannon
                SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);
                cannon = {
                    static_cast<int>(enemy.x - enemy.width/8),
                    static_cast<int>(enemy.y - enemy.height/2),
                    static_cast<int>(enemy.width/4),
                    static_cast<int>(enemy.height)
                };
                SDL_RenderFillRect(renderer, &cannon);
                
                // Reinforced base
                SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
                base = {
                    static_cast<int>(enemy.x - enemy.width/2 - 10),
                    static_cast<int>(enemy.y - enemy.height/4),
                    static_cast<int>(enemy.width + 20),
                    static_cast<int>(enemy.height/4 + 10)
                };
                SDL_RenderFillRect(renderer, &base);
                break;
                
            // AIR category enemies
            case ENEMY_NEURAL:
                // Neural Network - complex interconnected pattern
                for (int i = 0; i < 6; i++) {
                    float angle = i * M_PI / 3;
                    float r = enemy.width/2 * (0.7f + 0.3f * sin(enemy.aiPatternTimer + i));
                    hexPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * r),
                        static_cast<int>(enemy.y + sin(angle) * r)
                    };
                }
                for (int i = 0; i < 6; i++) {
                    int next = (i + 1) % 6;
                    SDL_RenderDrawLine(renderer, hexPoints[i].x, hexPoints[i].y, hexPoints[next].x, hexPoints[next].y);
                    // Draw connections to center
                    SDL_RenderDrawLine(renderer, hexPoints[i].x, hexPoints[i].y, static_cast<int>(enemy.x), static_cast<int>(enemy.y));
                }
                break;
                
            case ENEMY_PREDICTIVE:
                // Predictive AI - rotating diamond with predictive lines
                for (int i = 0; i < 4; i++) {
                    float angle = i * M_PI / 2 + enemy.aiPatternTimer * 0.5f;
                    points[i] = {
                        static_cast<int>(enemy.x + cos(angle) * enemy.width/2),
                        static_cast<int>(enemy.y + sin(angle) * enemy.height/2)
                    };
                }
                for (int i = 0; i < 4; i++) {
                    int next = (i + 1) % 4;
                    SDL_RenderDrawLine(renderer, points[i].x, points[i].y, points[next].x, points[next].y);
                }
                // Predictive lines
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
                for (int i = 0; i < 8; i++) {
                    float angle = i * M_PI / 4;
                    SDL_RenderDrawLine(renderer, static_cast<int>(enemy.x), static_cast<int>(enemy.y),
                                     static_cast<int>(enemy.x + cos(angle) * enemy.width),
                                     static_cast<int>(enemy.y + sin(angle) * enemy.height));
                }
                break;
                
            case ENEMY_ADAPTIVE: {
                // Adaptive Learning - morphing shape
                int sides = 6 + static_cast<int>(sin(enemy.aiPatternTimer) * 2);
                for (int i = 0; i < sides; i++) {
                    float angle = i * 2 * M_PI / sides + enemy.aiPatternTimer * 0.3f;
                    float r = enemy.width/2 * (0.8f + 0.2f * sin(enemy.aiPatternTimer * 2 + i));
                    hexPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * r),
                        static_cast<int>(enemy.y + sin(angle) * r)
                    };
                }
                for (int i = 0; i < sides; i++) {
                    int next = (i + 1) % sides;
                    SDL_RenderDrawLine(renderer, hexPoints[i].x, hexPoints[i].y, hexPoints[next].x, hexPoints[next].y);
                }
                break;
            }
                
            case ENEMY_SWARM:
                // Swarm Intelligence - multiple small connected units
                for (int i = 0; i < 5; i++) {
                    float angle = i * 2 * M_PI / 5;
                    float offset = sin(enemy.aiPatternTimer + i) * 10;
                    float x = enemy.x + cos(angle) * (enemy.width/3 + offset);
                    float y = enemy.y + sin(angle) * (enemy.height/3 + offset);
                    SDL_Rect smallRect = {
                        static_cast<int>(x - 5),
                        static_cast<int>(y - 5),
                        10, 10
                    };
                    SDL_RenderFillRect(renderer, &smallRect);
                }
                // Draw connections
                SDL_SetRenderDrawColor(renderer, 255, 128, 0, 100);
                for (int i = 0; i < 5; i++) {
                    for (int j = i + 1; j < 5; j++) {
                        float angle1 = i * 2 * M_PI / 5;
                        float angle2 = j * 2 * M_PI / 5;
                        float offset1 = sin(enemy.aiPatternTimer + i) * 10;
                        float offset2 = sin(enemy.aiPatternTimer + j) * 10;
                        float x1 = enemy.x + cos(angle1) * (enemy.width/3 + offset1);
                        float y1 = enemy.y + sin(angle1) * (enemy.height/3 + offset1);
                        float x2 = enemy.x + cos(angle2) * (enemy.width/3 + offset2);
                        float y2 = enemy.y + sin(angle2) * (enemy.height/3 + offset2);
                        SDL_RenderDrawLine(renderer, static_cast<int>(x1), static_cast<int>(y1), static_cast<int>(x2), static_cast<int>(y2));
                    }
                }
                break;
                
            case ENEMY_QUANTUM:
                // Quantum AI - overlapping circles with phase effects
                for (int i = 0; i < 3; i++) {
                    float phase = enemy.aiPatternTimer + i * 2 * M_PI / 3;
                    float r = enemy.width/2 * (0.5f + 0.5f * sin(phase));
                    centerX = static_cast<int>(enemy.x + cos(phase) * 10);
                    centerY = static_cast<int>(enemy.y + sin(phase) * 10);
                    radius = static_cast<int>(r);
                    
                    for (int angle = 0; angle < 360; angle += 15) {
                        float rad = angle * M_PI / 180.0f;
                        int x1 = centerX + static_cast<int>(cos(rad) * radius);
                        int y1 = centerY + static_cast<int>(sin(rad) * radius);
                        int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                        int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                    }
                }
                break;
                
            // SOTA category enemies
            case ENEMY_CYBER:
                // Cybernetic Entity - circuit board pattern
                for (int i = 0; i < 8; i++) {
                    float angle = i * M_PI / 4;
                    octagonPoints[i] = {
                        static_cast<int>(enemy.x + cos(angle) * enemy.width/2),
                        static_cast<int>(enemy.y + sin(angle) * enemy.height/2)
                    };
                }
                for (int i = 0; i < 8; i++) {
                    int next = (i + 1) % 8;
                    SDL_RenderDrawLine(renderer, octagonPoints[i].x, octagonPoints[i].y, octagonPoints[next].x, octagonPoints[next].y);
                }
                // Circuit lines
                SDL_SetRenderDrawColor(renderer, 0, 255, 0, 150);
                for (int i = 0; i < 4; i++) {
                    SDL_RenderDrawLine(renderer, static_cast<int>(enemy.x), static_cast<int>(enemy.y),
                                     octagonPoints[i*2].x, octagonPoints[i*2].y);
                }
                break;
                
            case ENEMY_NANO:
                // Nanite Swarm - cloud of small particles
                for (int i = 0; i < 12; i++) {
                    float angle = i * 2 * M_PI / 12 + enemy.aiPatternTimer;
                    float r = enemy.width/2 * (0.3f + 0.7f * sin(enemy.aiPatternTimer * 2 + i));
                    float x = enemy.x + cos(angle) * r;
                    float y = enemy.y + sin(angle) * r;
                    SDL_Rect nanoRect = {
                        static_cast<int>(x - 3),
                        static_cast<int>(y - 3),
                        6, 6
                    };
                    SDL_RenderFillRect(renderer, &nanoRect);
                }
                break;
                
            case ENEMY_PLASMA:
                // Plasma Construct - energy core with plasma tendrils
                // Core
                centerX = static_cast<int>(enemy.x);
                centerY = static_cast<int>(enemy.y);
                radius = static_cast<int>(enemy.width/3);
                for (int angle = 0; angle < 360; angle += 10) {
                    float rad = angle * M_PI / 180.0f;
                    int x1 = centerX + static_cast<int>(cos(rad) * radius);
                    int y1 = centerY + static_cast<int>(sin(rad) * radius);
                    int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                    int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
                // Tendrils
                SDL_SetRenderDrawColor(renderer, 255, 100, 255, 200);
                for (int i = 0; i < 6; i++) {
                    float angle = i * M_PI / 3 + enemy.aiPatternTimer * 0.5f;
                    float tendrilLength = enemy.width/2 * (1.0f + 0.5f * sin(enemy.aiPatternTimer * 3 + i));
                    SDL_RenderDrawLine(renderer, centerX, centerY,
                                     static_cast<int>(enemy.x + cos(angle) * tendrilLength),
                                     static_cast<int>(enemy.y + sin(angle) * tendrilLength));
                }
                break;
                
            case ENEMY_GRAVITY: {
                // Gravity Manipulator - spiral with gravitational field
                // Spiral
                float prevX, prevY;
                for (int i = 0; i < 100; i++) {
                    float t = i * 0.1f + enemy.aiPatternTimer;
                    float r = t * 2;
                    if (r > enemy.width/2) break;
                    float x = enemy.x + cos(t * 3) * r;
                    float y = enemy.y + sin(t * 3) * r;
                    if (i > 0) {
                        SDL_RenderDrawLine(renderer, static_cast<int>(prevX), static_cast<int>(prevY), static_cast<int>(x), static_cast<int>(y));
                    }
                    prevX = x;
                    prevY = y;
                }
                // Gravity field
                SDL_SetRenderDrawColor(renderer, 100, 100, 255, 50);
                for (int r = 20; r < enemy.width/2; r += 15) {
                    for (int angle = 0; angle < 360; angle += 20) {
                        float rad = angle * M_PI / 180.0f;
                        int x1 = static_cast<int>(enemy.x + cos(rad) * r);
                        int y1 = static_cast<int>(enemy.y + sin(rad) * r);
                        int x2 = static_cast<int>(enemy.x + cos(rad) * (r + 1));
                        int y2 = static_cast<int>(enemy.y + sin(rad) * (r + 1));
                        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                    }
                }
                break;
            }
                
            case ENEMY_DIMENSIONAL:
                // Dimensional Entity - overlapping reality planes
                for (int plane = 0; plane < 3; plane++) {
                    float phase = enemy.aiPatternTimer + plane * 2 * M_PI / 3;
                    float alpha = 255 - plane * 60;
                    SDL_SetRenderDrawColor(renderer, 255, 0, 255, alpha);
                    
                    // Rotating square for each plane
                    for (int i = 0; i < 4; i++) {
                        float angle = i * M_PI / 2 + phase;
                        float size = enemy.width/2 * (1.0f - plane * 0.2f);
                        points[i] = {
                            static_cast<int>(enemy.x + cos(angle) * size),
                            static_cast<int>(enemy.y + sin(angle) * size)
                        };
                    }
                    for (int i = 0; i < 4; i++) {
                        int next = (i + 1) % 4;
                        SDL_RenderDrawLine(renderer, points[i].x, points[i].y, points[next].x, points[next].y);
                    }
                }
                break;
        }
        
        // Draw health bar for all enemies with health > 1
        if (enemy.maxHealth > 1) {
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            SDL_Rect healthBar = {
                static_cast<int>(enemy.x - enemy.width/2),
                static_cast<int>(enemy.y - enemy.height/2 - 10),
                static_cast<int>(enemy.width * (enemy.health / static_cast<float>(enemy.maxHealth))),
                4
            };
            SDL_RenderFillRect(renderer, &healthBar);
        }
        
        // Draw category indicator for advanced enemies
        if (enemy.category != CATEGORY_BASIC) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
            SDL_Rect categoryIndicator = {
                static_cast<int>(enemy.x - enemy.width/2 - 5),
                static_cast<int>(enemy.y - enemy.height/2 - 20),
                8, 8
            };
            if (enemy.category == CATEGORY_AIR) {
                // AIR indicator - blue square
                SDL_RenderFillRect(renderer, &categoryIndicator);
            } else if (enemy.category == CATEGORY_SOTA) {
                // SOTA indicator - diamond
                SDL_Point diamond[4] = {
                    {static_cast<int>(enemy.x - enemy.width/2 - 1), static_cast<int>(enemy.y - enemy.height/2 - 16)},
                    {static_cast<int>(enemy.x - enemy.width/2 - 9), static_cast<int>(enemy.y - enemy.height/2 - 12)},
                    {static_cast<int>(enemy.x - enemy.width/2 - 1), static_cast<int>(enemy.y - enemy.height/2 - 8)},
                    {static_cast<int>(enemy.x - enemy.width/2 + 7), static_cast<int>(enemy.y - enemy.height/2 - 12)}
                };
                for (int i = 0; i < 4; i++) {
                    int next = (i + 1) % 4;
                    SDL_RenderDrawLine(renderer, diamond[i].x, diamond[i].y, diamond[next].x, diamond[next].y);
                }
            }
        }
    }
    
    // Draw powerups
    for (const auto& powerup : powerups) {
        if (!powerup.active) continue;
        
        // Apply scale transformation
        float scaledWidth = powerup.width * powerup.scale;
        float scaledHeight = powerup.height * powerup.scale;
        
        SDL_SetRenderDrawColor(renderer, powerup.color.r, powerup.color.g, powerup.color.b, powerup.alpha);
        
        // Draw powerup based on type
        SDL_Point boltPoints[4];
        SDL_Point starPoints[10];
        SDL_Rect horizontal, vertical;
        int centerX, centerY, radius;
        
        switch (powerup.type) {
            case POWERUP_SPEED:
                // Speed boost - yellow lightning bolt
                boltPoints[0] = {static_cast<int>(powerup.x), static_cast<int>(powerup.y - scaledHeight/2)};
                boltPoints[1] = {static_cast<int>(powerup.x - scaledWidth/4), static_cast<int>(powerup.y)};
                boltPoints[2] = {static_cast<int>(powerup.x + scaledWidth/4), static_cast<int>(powerup.y)};
                boltPoints[3] = {static_cast<int>(powerup.x), static_cast<int>(powerup.y + scaledHeight/2)};
                // Draw lightning bolt using lines
                for (int i = 0; i < 4; i++) {
                    int next = (i + 1) % 4;
                    SDL_RenderDrawLine(renderer, boltPoints[i].x, boltPoints[i].y, boltPoints[next].x, boltPoints[next].y);
                }
                break;
                
            case POWERUP_SHIELD:
                // Shield - blue circle
                centerX = static_cast<int>(powerup.x);
                centerY = static_cast<int>(powerup.y);
                radius = static_cast<int>(scaledWidth/2);
                
                for (int angle = 0; angle < 360; angle += 10) {
                    float rad = angle * M_PI / 180.0f;
                    int x1 = centerX + static_cast<int>(cos(rad) * radius);
                    int y1 = centerY + static_cast<int>(sin(rad) * radius);
                    int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                    int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
                break;
                
            case POWERUP_MULTIPLIER:
                // Score multiplier - green star
                for (int i = 0; i < 10; i++) {
                    float angle = i * M_PI / 5;
                    float r = (i % 2 == 0) ? scaledWidth/2 : scaledWidth/4;
                    starPoints[i] = {
                        static_cast<int>(powerup.x + cos(angle) * r),
                        static_cast<int>(powerup.y + sin(angle) * r)
                    };
                }
                // Draw star using lines
                for (int i = 0; i < 10; i++) {
                    int next = (i + 1) % 10;
                    SDL_RenderDrawLine(renderer, starPoints[i].x, starPoints[i].y, starPoints[next].x, starPoints[next].y);
                }
                break;
                
            case POWERUP_TIME:
                // Time extension - purple clock
                centerX = static_cast<int>(powerup.x);
                centerY = static_cast<int>(powerup.y);
                radius = static_cast<int>(scaledWidth/2);
                
                for (int angle = 0; angle < 360; angle += 10) {
                    float rad = angle * M_PI / 180.0f;
                    int x1 = centerX + static_cast<int>(cos(rad) * radius);
                    int y1 = centerY + static_cast<int>(sin(rad) * radius);
                    int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                    int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
                }
                // Clock hands
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                SDL_RenderDrawLine(renderer, static_cast<int>(powerup.x), static_cast<int>(powerup.y),
                                 static_cast<int>(powerup.x), static_cast<int>(powerup.y - scaledWidth/3));
                SDL_RenderDrawLine(renderer, static_cast<int>(powerup.x), static_cast<int>(powerup.y),
                                 static_cast<int>(powerup.x + scaledWidth/4), static_cast<int>(powerup.y));
                break;
                
            case POWERUP_WEAPON:
                // Weapon upgrade - red cross
                horizontal = {
                    static_cast<int>(powerup.x - scaledWidth/2),
                    static_cast<int>(powerup.y - scaledHeight/6),
                    static_cast<int>(scaledWidth),
                    static_cast<int>(scaledHeight/3)
                };
                vertical = {
                    static_cast<int>(powerup.x - scaledWidth/6),
                    static_cast<int>(powerup.y - scaledHeight/2),
                    static_cast<int>(scaledWidth/3),
                    static_cast<int>(scaledHeight)
                };
                SDL_RenderFillRect(renderer, &horizontal);
                SDL_RenderFillRect(renderer, &vertical);
                break;
        }
    }
    
    // Draw player
    if (player.active) {
        // Draw shield if active
        if (player.shieldActive) {
            SDL_SetRenderDrawColor(renderer, 0, 255, 255, 50);
            // Draw shield circle using lines
            int centerX = static_cast<int>(player.x);
            int centerY = static_cast<int>(player.y);
            int radius = static_cast<int>(player.width/2 + 10);
            
            for (int angle = 0; angle < 360; angle += 10) {
                float rad = angle * M_PI / 180.0f;
                int x1 = centerX + static_cast<int>(cos(rad) * radius);
                int y1 = centerY + static_cast<int>(sin(rad) * radius);
                int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
        }
        
        // Draw player ship
        SDL_SetRenderDrawColor(renderer, player.color.r, player.color.g, player.color.b, player.alpha);
        
        // Ship body
        SDL_Point shipPoints[4] = {
            {static_cast<int>(player.x), static_cast<int>(player.y - player.height/2)},
            {static_cast<int>(player.x - player.width/2), static_cast<int>(player.y + player.height/2)},
            {static_cast<int>(player.x), static_cast<int>(player.y + player.height/4)},
            {static_cast<int>(player.x + player.width/2), static_cast<int>(player.y + player.height/2)}
        };
        // Draw ship using lines
        for (int i = 0; i < 4; i++) {
            int next = (i + 1) % 4;
            SDL_RenderDrawLine(renderer, shipPoints[i].x, shipPoints[i].y, shipPoints[next].x, shipPoints[next].y);
        }
        
        // Engine glow
        SDL_SetRenderDrawColor(renderer, 255, 100, 0, 150);
        SDL_Rect engineGlow = {
            static_cast<int>(player.x - player.width/4),
            static_cast<int>(player.y + player.height/4),
            static_cast<int>(player.width/2),
            static_cast<int>(player.height/4)
        };
        SDL_RenderFillRect(renderer, &engineGlow);
    }
    
    // Draw HUD
    drawHUD();
}

void Game::renderGameOver() {
    // Darken the game screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_Rect overlay = {0, 0, 1200, 800};
    SDL_RenderFillRect(renderer, &overlay);
    
    // Game over text
    drawHologramEffect("GAME OVER", 400, 250, {255, 0, 0, 255});
    
    // Final score
    drawGlowingText("Final Score: " + std::to_string(score), 480, 350, {255, 255, 255, 255});
    
    // Level reached
    drawGlowingText("Level Reached: " + std::to_string(level), 480, 400, {255, 255, 255, 255});
    
    // Restart prompt
    drawGlowingText("Press R to Restart", 480, 500, {255, 255, 255, 255});
    drawGlowingText("Press ENTER for Menu", 480, 550, {255, 255, 255, 255});
    
    // The futures event message
    drawHologramEffect("THE FUTURES EVENT HAS ENDED", 250, 650, {255, 255, 0, 255});
}

void Game::renderHighScores() {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, 5, 5, 15, 255);
    SDL_RenderClear(renderer);
    
    // Title
    drawHologramEffect("HIGH SCORES", 450, 100, {0, 255, 255, 255});
    
    // High scores list
    int y = 200;
    for (size_t i = 0; i < highScores.size() && i < 10; i++) {
        std::string scoreText = std::to_string(i + 1) + ". " + highScores[i].first + " - " +
                               std::to_string(highScores[i].second);
        drawText(scoreText, 500, y, {255, 255, 255, 255});
        y += 40;
    }
    
    // Back prompt
    drawGlowingText("Press ESC or ENTER to return to menu", 350, 650, {255, 255, 255, 255});
}

// void Game::renderProjectShowcase() {
//     // Clear screen
//     SDL_SetRenderDrawColor(renderer, 5, 5, 15, 255);
//     SDL_RenderClear(renderer);
    
//     // Title with hologram effect
//     drawHologramEffect("PROJECT SHOWCASE", 300, 80, {0, 255, 255, 255});
    
//     // Subtitle
//     drawGlowingText("FUTURES COUNTDOWN - 2 DAYS LEFT", 420, 140, {255, 255, 0, 255});
    
//     // Project information
//     drawGlowingText("Advanced Enemy AI Systems", 400, 220, {255, 255, 255, 255});
//     drawText("• AIR Category: Neural Networks & Quantum AI", 350, 280, {0, 255, 255, 255});
//     drawText("• SOTA Category: Cybernetics & Dimensional Entities", 350, 320, {255, 0, 255, 255});
//     drawText("• Enhanced Combat Mechanics", 350, 360, {255, 255, 0, 255});
//     drawText("• Adaptive Difficulty Scaling", 350, 400, {0, 255, 0, 255});
    
//     // Enemy showcase section
//     drawGlowingText("Enemy Categories", 450, 460, {255, 255, 255, 255});
    
//     // AIR category showcase
//     drawText("AIR (Artificial Intelligence Research):", 200, 520, {0, 255, 255, 255});
//     drawText("• Neural Network: Complex pattern processing", 220, 550, {255, 255, 255, 255});
//     drawText("• Predictive AI: Anticipates player movement", 220, 580, {255, 255, 255, 255});
//     drawText("• Adaptive Learning: Learns from combat data", 220, 610, {255, 255, 255, 255});
    
//     // SOTA category showcase
//     drawText("SOTA (State-of-the-Art):", 700, 520, {255, 0, 255, 255});
//     drawText("• Cybernetic Entity: Tactical positioning", 720, 550, {255, 255, 255, 255});
//     drawText("• Gravity Manipulator: Warps space-time", 720, 580, {255, 255, 255, 255});
//     drawText("• Dimensional Entity: Phase shifting abilities", 720, 610, {255, 255, 255, 255});
    
//     // Back prompt
//     drawGlowingText("Press ESC or ENTER to return to menu", 350, 720, {255, 255, 255, 255});
// }

void Game::renderWorldEditor() {
    // Draw grid background
    drawGridBackground();
    
    // Draw world tiles
    drawWorld();
    
    // Draw grid overlay if enabled
    if (showGrid) {
        drawGrid();
    }
    
    // Draw editing UI
    drawEditingUI();
    
    // Draw mouse preview
    drawMousePreview();
}

void Game::drawGrid() {
    SDL_SetRenderDrawColor(renderer, 50, 50, 100, 100);
    
    // Draw grid lines
    for (int x = 0; x < 1200; x += gridSize) {
        SDL_RenderDrawLine(renderer, x, 0, x, 800);
    }
    for (int y = 0; y < 800; y += gridSize) {
        SDL_RenderDrawLine(renderer, 0, y, 1200, y);
    }
}

void Game::drawWorld() {
    for (size_t y = 0; y < worldData.size(); y++) {
        for (size_t x = 0; x < worldData[y].size(); x++) {
            int tileType = worldData[y][x];
            if (tileType != TILE_EMPTY) {
                drawTile(x * gridSize, y * gridSize, static_cast<TileType>(tileType), worldColors[y][x]);
            }
        }
    }
}

void Game::drawTile(int x, int y, TileType type, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    switch (type) {
        case TILE_WALL: {
            // Draw wall as filled rectangle
            SDL_Rect wallRect = {x, y, gridSize, gridSize};
            SDL_RenderFillRect(renderer, &wallRect);
            // Draw border
            SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
            SDL_RenderDrawRect(renderer, &wallRect);
            break;
        }
            
        case TILE_PLATFORM: {
            // Draw platform as filled rectangle
            SDL_Rect platformRect = {x, y, gridSize, gridSize/2};
            SDL_RenderFillRect(renderer, &platformRect);
            // Draw border
            SDL_SetRenderDrawColor(renderer, 200, 150, 100, 255);
            SDL_RenderDrawRect(renderer, &platformRect);
            break;
        }
            
        case TILE_SPIKE: {
            // Draw spike as triangle
            SDL_Point spikePoints[3] = {
                {x + gridSize/2, y},
                {x, y + gridSize},
                {x + gridSize, y + gridSize}
            };
            for (int i = 0; i < 3; i++) {
                int next = (i + 1) % 3;
                SDL_RenderDrawLine(renderer, spikePoints[i].x, spikePoints[i].y, spikePoints[next].x, spikePoints[next].y);
            }
            break;
        }
            
        case TILE_TELEPORTER: {
            // Draw teleporter as circle
            int centerX = x + gridSize/2;
            int centerY = y + gridSize/2;
            int radius = gridSize/3;
            for (int angle = 0; angle < 360; angle += 10) {
                float rad = angle * M_PI / 180.0f;
                int x1 = centerX + static_cast<int>(cos(rad) * radius);
                int y1 = centerY + static_cast<int>(sin(rad) * radius);
                int x2 = centerX + static_cast<int>(cos(rad) * (radius + 1));
                int y2 = centerY + static_cast<int>(sin(rad) * (radius + 1));
                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
            // Draw inner circle
            SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);
            for (int angle = 0; angle < 360; angle += 15) {
                float rad = angle * M_PI / 180.0f;
                int x1 = centerX + static_cast<int>(cos(rad) * radius/2);
                int y1 = centerY + static_cast<int>(sin(rad) * radius/2);
                int x2 = centerX + static_cast<int>(cos(rad) * (radius/2 + 1));
                int y2 = centerY + static_cast<int>(sin(rad) * (radius/2 + 1));
                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
            break;
        }
            
        case TILE_POWERUP_SPAWNER: {
            // Draw powerup spawner as star
            SDL_Point starPoints[10];
            for (int i = 0; i < 10; i++) {
                float angle = i * M_PI / 5;
                float r = (i % 2 == 0) ? gridSize/2 : gridSize/4;
                starPoints[i] = {
                    x + gridSize/2 + static_cast<int>(cos(angle) * r),
                    y + gridSize/2 + static_cast<int>(sin(angle) * r)
                };
            }
            for (int i = 0; i < 10; i++) {
                int next = (i + 1) % 10;
                SDL_RenderDrawLine(renderer, starPoints[i].x, starPoints[i].y, starPoints[next].x, starPoints[next].y);
            }
            break;
        }
            
        case TILE_ENEMY_SPAWNER: {
            // Draw enemy spawner as skull
            SDL_Rect skullRect = {x + gridSize/4, y + gridSize/4, gridSize/2, gridSize/2};
            SDL_RenderFillRect(renderer, &skullRect);
            // Draw eye sockets
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_Rect leftEye = {x + gridSize/3, y + gridSize/3, gridSize/8, gridSize/8};
            SDL_Rect rightEye = {x + gridSize*2/3 - gridSize/8, y + gridSize/3, gridSize/8, gridSize/8};
            SDL_RenderFillRect(renderer, &leftEye);
            SDL_RenderFillRect(renderer, &rightEye);
            break;
        }
            
        case TILE_DECORATION: {
            // Draw decoration as diamond
            SDL_Point diamond[4] = {
                {x + gridSize/2, y},
                {x, y + gridSize/2},
                {x + gridSize/2, y + gridSize},
                {x + gridSize, y + gridSize/2}
            };
            for (int i = 0; i < 4; i++) {
                int next = (i + 1) % 4;
                SDL_RenderDrawLine(renderer, diamond[i].x, diamond[i].y, diamond[next].x, diamond[next].y);
            }
            break;
        }
            
        case TILE_HAZARD: {
            // Draw hazard as warning symbol
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
            SDL_Point warningPoints[3] = {
                {x + gridSize/2, y + gridSize/4},
                {x + gridSize/4, y + gridSize*3/4},
                {x + gridSize*3/4, y + gridSize*3/4}
            };
            for (int i = 0; i < 3; i++) {
                int next = (i + 1) % 3;
                SDL_RenderDrawLine(renderer, warningPoints[i].x, warningPoints[i].y, warningPoints[next].x, warningPoints[next].y);
            }
            break;
        }
            
        case TILE_BONUS: {
            // Draw bonus as plus sign
            SDL_Rect horizontal = {x + gridSize/4, y + gridSize/2 - gridSize/8, gridSize/2, gridSize/4};
            SDL_Rect vertical = {x + gridSize/2 - gridSize/8, y + gridSize/4, gridSize/4, gridSize/2};
            SDL_RenderFillRect(renderer, &horizontal);
            SDL_RenderFillRect(renderer, &vertical);
            break;
        }
    }
}

void Game::drawEditingUI() {
    // Draw editing mode indicator
    drawHologramEffect("WORLD EDITOR", 400, 30, {0, 255, 255, 255});
    
    // Draw selected tile type
    std::string tileText = "Selected: ";
    switch (selectedTileType) {
        case TILE_WALL: tileText += "Wall"; break;
        case TILE_PLATFORM: tileText += "Platform"; break;
        case TILE_SPIKE: tileText += "Spike"; break;
        case TILE_TELEPORTER: tileText += "Teleporter"; break;
        case TILE_POWERUP_SPAWNER: tileText += "Powerup Spawner"; break;
        case TILE_ENEMY_SPAWNER: tileText += "Enemy Spawner"; break;
        case TILE_DECORATION: tileText += "Decoration"; break;
        case TILE_HAZARD: tileText += "Hazard"; break;
        case TILE_BONUS: tileText += "Bonus"; break;
        default: tileText += "Empty"; break;
    }
    drawGlowingText(tileText, 20, 80, {255, 255, 255, 255});
    
    // Draw current edit mode
    std::string modeText = "Mode: ";
    switch (currentEditMode) {
        case EDIT_PLACE: modeText += "Place"; break;
        case ERASE: modeText += "Erase"; break;
        case EYEDROPPER: modeText += "Eyedropper"; break;
        case MOVE: modeText += "Move"; break;
        case ROTATE: modeText += "Rotate"; break;
        case PAINT: modeText += "Paint"; break;
        case FILL: modeText += "Fill"; break;
        case MIRROR: modeText += "Mirror"; break;
        case PATTERN: modeText += "Pattern"; break;
        case SCULPT: modeText += "Sculpt"; break;
    }
    drawGlowingText(modeText, 20, 110, {255, 255, 0, 255});
    
    // Draw brush information
    std::string brushText = "Brush: ";
    switch (currentBrushType) {
        case BRUSH_SINGLE: brushText += "Single"; break;
        case BRUSH_LINE: brushText += "Line"; break;
        case BRUSH_CIRCLE: brushText += "Circle"; break;
        case BRUSH_SQUARE: brushText += "Square"; break;
        case BRUSH_SPIRAL: brushText += "Spiral"; break;
        case BRUSH_RANDOM: brushText += "Random"; break;
        case BRUSH_GRADIENT: brushText += "Gradient"; break;
        case BRUSH_WAVE: brushText += "Wave"; break;
    }
    drawGlowingText(brushText, 20, 140, {0, 255, 0, 255});
    
    // Draw brush size
    std::string sizeText = "Brush Size: " + std::to_string(static_cast<int>(brushSize));
    drawGlowingText(sizeText, 20, 170, {255, 0, 255, 255});
    
    // Draw edit style
    std::string styleText = "Style: ";
    switch (currentEditStyle) {
        case STYLE_NATURAL: styleText += "Natural"; break;
        case STYLE_TECHNO: styleText += "Techno"; break;
        case STYLE_ORGANIC: styleText += "Organic"; break;
        case STYLE_GEOMETRIC: styleText += "Geometric"; break;
        case STYLE_CHAOTIC: styleText += "Chaotic"; break;
        case STYLE_HARMONIC: styleText += "Harmonic"; break;
    }
    drawGlowingText(styleText, 20, 200, {255, 165, 0, 255});
    
    // Draw enhanced controls
    drawText("Enhanced Controls:", 20, 240, {255, 255, 255, 255});
    drawText("R: Wall | P: Platform | S: Spike | T: Teleporter", 20, 270, {200, 200, 200, 255});
    drawText("W: Powerup Spawner | E: Enemy Spawner | D: Decoration", 20, 300, {200, 200, 200, 255});
    drawText("H: Hazard | B: Bonus | G: Toggle Grid | C: Toggle Coords", 20, 330, {200, 200, 200, 255});
    drawText("TAB: Cycle Tool | Z: Undo | Y: Redo | F1: Help", 20, 360, {200, 200, 200, 255});
    drawText("F2: Save | F3: Load | F4: Toggle Edit | +/-: Brush Size", 20, 390, {200, 200, 200, 255});
    drawText("Mouse Wheel: Brush Size", 20, 420, {200, 200, 200, 255});
    drawText("ESC: Exit Edit Mode", 20, 450, {200, 200, 200, 255});
    
    // Draw coordinates if enabled
    if (showCoordinates) {
        int gridX = input.mouseX / gridSize;
        int gridY = input.mouseY / gridSize;
        std::string coordText = "Grid: (" + std::to_string(gridX) + ", " + std::to_string(gridY) + ")";
        drawGlowingText(coordText, 20, 750, {0, 255, 255, 255});
    }
    
    // Draw edit hints if enabled
    if (showEditHints) {
        drawEditHints();
    }
    
    // Draw palette
    drawPalette();
    
    // Draw edit tools
    // drawEditTools();
}

void Game::drawMousePreview() {
    // Draw preview of selected tile at mouse position
    int gridX = input.mouseX / gridSize;
    int gridY = input.mouseY / gridSize;
    
    // Calculate preview position
    int previewX = gridX * gridSize;
    int previewY = gridY * gridSize;
    
    // Draw brush preview if enabled
    if (showBrushPreview) {
        // Draw brush size indicator
        int brushRadius = static_cast<int>(brushSize * gridSize);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 30);
        
        // Draw brush circle
        for (int angle = 0; angle < 360; angle += 10) {
            float rad = angle * M_PI / 180.0f;
            int x1 = input.mouseX + static_cast<int>(cos(rad) * brushRadius);
            int y1 = input.mouseY + static_cast<int>(sin(rad) * brushRadius);
            int x2 = input.mouseX + static_cast<int>(cos(rad) * (brushRadius + 1));
            int y2 = input.mouseY + static_cast<int>(sin(rad) * (brushRadius + 1));
            SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        }
        
        // Draw brush center
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
        SDL_Rect centerRect = {input.mouseX - 2, input.mouseY - 2, 4, 4};
        SDL_RenderFillRect(renderer, &centerRect);
    }
    
    // Draw grid preview
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 50);
    SDL_Rect previewRect = {previewX, previewY, gridSize, gridSize};
    SDL_RenderDrawRect(renderer, &previewRect);
    
    // Draw tile preview
    if (selectedTileType != TILE_EMPTY) {
        // Create a temporary color with alpha
        SDL_Color previewColor = worldColors[gridY][gridX];
        previewColor.a = 128;
        drawTile(previewX, previewY, static_cast<TileType>(selectedTileType), previewColor);
    }
    
    // Draw edit style preview
    if (currentEditStyle != STYLE_NATURAL) {
        drawEditStylePreview();
    }
}

void Game::setTileAt(int x, int y, TileType type) {
    if (x >= 0 && x < worldData[0].size() && y >= 0 && y < worldData.size()) {
        worldData[y][x] = static_cast<int>(type);
        
        // Set color based on tile type
        switch (type) {
            case TILE_WALL:
                worldColors[y][x] = {100, 100, 100, 255};
                break;
            case TILE_PLATFORM:
                worldColors[y][x] = {150, 75, 0, 255};
                break;
            case TILE_SPIKE:
                worldColors[y][x] = {255, 0, 0, 255};
                break;
            case TILE_TELEPORTER:
                worldColors[y][x] = {255, 0, 255, 255};
                break;
            case TILE_POWERUP_SPAWNER:
                worldColors[y][x] = {255, 255, 0, 255};
                break;
            case TILE_ENEMY_SPAWNER:
                worldColors[y][x] = {255, 0, 0, 255};
                break;
            case TILE_DECORATION:
                worldColors[y][x] = {0, 255, 255, 255};
                break;
            case TILE_HAZARD:
                worldColors[y][x] = {255, 165, 0, 255};
                break;
            case TILE_BONUS:
                worldColors[y][x] = {0, 255, 0, 255};
                break;
            default:
                worldColors[y][x] = {0, 0, 0, 0};
                break;
        }
    }
}

void Game::renderPauseOverlay() {
    // Darken the screen
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_Rect overlay = {0, 0, 1200, 800};
    SDL_RenderFillRect(renderer, &overlay);
    
    // Pause text
    drawHologramEffect("PAUSED", 500, 350, {255, 255, 0, 255});
    
    // Resume prompt
    drawGlowingText("Press ESC to Resume", 450, 450, {255, 255, 255, 255});
}

void Game::drawHUD() {
    // Score
    drawGlowingText("Score: " + std::to_string(score), 20, 30, {0, 255, 255, 255});
    
    // Lives
    drawGlowingText("Lives: " + std::to_string(lives), 20, 60, {255, 0, 0, 255});
    
    // Level
    drawGlowingText("Level: " + std::to_string(level), 20, 90, {255, 255, 0, 255});
    
    // Time remaining
    int minutes = static_cast<int>(timeRemaining) / 60;
    int seconds = static_cast<int>(timeRemaining) % 60;
    std::string timeStr = "Time: " + std::to_string(minutes) + ":" + 
                         (seconds < 10 ? "0" : "") + std::to_string(seconds);
    SDL_Color timeColor;
    if (timeRemaining < 30) {
        timeColor = {255, 0, 0, 255};
    } else {
        timeColor = {0, 255, 0, 255};
    }
    drawGlowingText(timeStr, 20, 120, timeColor);
    
    // Time progress bar
    float timePercentage = timeRemaining / 120.0f;
    SDL_Color barColor;
    if (timeRemaining < 30) {
        barColor = {255, 0, 0, 255};
    } else {
        barColor = {0, 255, 0, 255};
    }
    SDL_SetRenderDrawColor(renderer, barColor.r, barColor.g, barColor.b, barColor.a);
    SDL_Rect barRect = {200, 120, static_cast<int>(300 * timePercentage), 20};
    SDL_RenderFillRect(renderer, &barRect);
    
    // Border
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_Rect borderRect = {200, 120, 300, 20};
    SDL_RenderDrawRect(renderer, &borderRect);
    
    // Shield indicator
    if (player.shieldActive) {
        drawGlowingText("SHIELD ACTIVE", 20, 150, {0, 255, 255, 255});
    }
    
    // Weapon level
    drawGlowingText("Weapon: LVL " + std::to_string(player.weaponLevel), 20, 180, {255, 0, 0, 255});
    
    // Controls hint
    drawText("ESC: Pause | SPACE: Shoot | WASD: Move", 20, 750, {255, 255, 255, 255});
}

void Game::drawGridBackground() {
    SDL_SetRenderDrawColor(renderer, 20, 20, 40, 50);
    
    // Draw grid lines
    for (int x = 0; x < 1200; x += 50) {
        SDL_RenderDrawLine(renderer, x, 0, x, 800);
    }
    for (int y = 0; y < 800; y += 50) {
        SDL_RenderDrawLine(renderer, 0, y, 1200, y);
    }
    
    // Draw corner decorations
    SDL_SetRenderDrawColor(renderer, 0, 255, 255, 100);
    for (int i = 0; i < 3; i++) {
        SDL_RenderDrawLine(renderer, 0, i * 10, i * 10, 0);
        SDL_RenderDrawLine(renderer, 1200 - i * 10, 0, 1200, i * 10);
        SDL_RenderDrawLine(renderer, 1200, 800 - i * 10, 1200 - i * 10, 800);
        SDL_RenderDrawLine(renderer, i * 10, 800, 0, 800 - i * 10);
    }
}

void Game::drawRadar() {
    // Radar position and size
    int radarX = 1050;
    int radarY = 100;
    int radarRadius = 120;
    
    // Radar background
    SDL_SetRenderDrawColor(renderer, 0, 50, 0, 150);
    // Draw radar background circle using lines
    for (int angle = 0; angle < 360; angle += 10) {
        float rad = angle * M_PI / 180.0f;
        int x1 = radarX + static_cast<int>(cos(rad) * radarRadius);
        int y1 = radarY + static_cast<int>(sin(rad) * radarRadius);
        int x2 = radarX + static_cast<int>(cos(rad) * (radarRadius + 1));
        int y2 = radarY + static_cast<int>(sin(rad) * (radarRadius + 1));
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
    }
    
    // Radar border
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    // Draw radar border circle using lines
    for (int angle = 0; angle < 360; angle += 5) {
        float rad = angle * M_PI / 180.0f;
        int x1 = radarX + static_cast<int>(cos(rad) * radarRadius);
        int y1 = radarY + static_cast<int>(sin(rad) * radarRadius);
        int x2 = radarX + static_cast<int>(cos(rad) * (radarRadius + 1));
        int y2 = radarY + static_cast<int>(sin(rad) * (radarRadius + 1));
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
    }
    
    // Radar grid lines
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 100);
    for (int i = 1; i < 4; i++) {
        // Draw radar grid circles using lines
        for (int angle = 0; angle < 360; angle += 10) {
            float rad = angle * M_PI / 180.0f;
            int x1 = radarX + static_cast<int>(cos(rad) * (radarRadius * i / 4));
            int y1 = radarY + static_cast<int>(sin(rad) * (radarRadius * i / 4));
            int x2 = radarX + static_cast<int>(cos(rad) * (radarRadius * i / 4 + 1));
            int y2 = radarY + static_cast<int>(sin(rad) * (radarRadius * i / 4 + 1));
            SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        }
    }
    for (int i = 0; i < 4; i++) {
        float angle = i * M_PI / 2;
        SDL_RenderDrawLine(renderer, radarX, radarY,
                         radarX + static_cast<int>(cos(angle) * radarRadius),
                         radarY + static_cast<int>(sin(angle) * radarRadius));
    }
    
    // Scan line
    float scanAngle = (SDL_GetTicks() / 20.0f) * M_PI / 180.0f;
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 200);
    SDL_RenderDrawLine(renderer, radarX, radarY,
                     radarX + static_cast<int>(cos(scanAngle) * radarRadius),
                     radarY + static_cast<int>(sin(scanAngle) * radarRadius));
    
    // Blips for enemies
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    for (const auto& enemy : enemies) {
        if (!enemy.active) continue;
        
        // Calculate relative position to player
        float relX = (enemy.x - player.x) / 10.0f;
        float relY = (enemy.y - player.y) / 10.0f;
        float distance = sqrt(relX * relX + relY * relY);
        
        if (distance <= radarRadius) {
            int blipX = radarX + static_cast<int>(relX);
            int blipY = radarY + static_cast<int>(relY);
            // Draw blip as a small square
            SDL_Rect blipRect = {blipX - 3, blipY - 3, 6, 6};
            SDL_RenderFillRect(renderer, &blipRect);
        }
    }
    
    // Player blip (center)
    SDL_SetRenderDrawColor(renderer, 0, 255, 255, 255);
    // Draw player blip as a small square
    SDL_Rect playerBlip = {radarX - 4, radarY - 4, 8, 8};
    SDL_RenderFillRect(renderer, &playerBlip);
}

void Game::drawButton(const Button& button) {
    SDL_Color color = button.hovered ? button.hoverColor : button.color;
    
    // Button background
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 200);
    SDL_Rect buttonRect = {button.x, button.y, button.width, button.height};
    SDL_RenderFillRect(renderer, &buttonRect);
    
    // Button border
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDrawRect(renderer, &buttonRect);
    
    // Button text
    drawText(button.text, button.x + 10, button.y + 10, {255, 255, 255, 255});
}

void Game::drawText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* font) {
    if (font == nullptr) font = this->font;
    if (font == nullptr) return;
    
    SDL_Surface* textSurface = TTF_RenderText_Solid(font, text.c_str(), color);
    if (textSurface == nullptr) {
        SDL_Log("Unable to render text surface! SDL_ttf Error: %s", TTF_GetError());
        return;
    }
    
    SDL_Texture* textTexture = SDL_CreateTextureFromSurface(renderer, textSurface);
    if (textTexture == nullptr) {
        SDL_Log("Unable to create texture from rendered text! SDL Error: %s", SDL_GetError());
        SDL_FreeSurface(textSurface);
        return;
    }
    
    SDL_Rect renderQuad = {x, y, textSurface->w, textSurface->h};
    SDL_RenderCopy(renderer, textTexture, nullptr, &renderQuad);
    
    SDL_DestroyTexture(textTexture);
    SDL_FreeSurface(textSurface);
}

void Game::drawGlowingText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* font) {
    // Draw shadow
    SDL_Color shadowColor = {0, 0, 0, 128};
    drawText(text, x + 3, y + 3, shadowColor, font);
    
    // Draw main text
    drawText(text, x, y, color, font);
}

void Game::drawHologramEffect(const std::string& text, int x, int y, SDL_Color color) {
    if (font == nullptr) return;
    
    // Hologram effect with multiple layers
    for (int i = 3; i > 0; i--) {
        SDL_Color hologramColor = {
            static_cast<Uint8>(color.r / (i + 1)),
            static_cast<Uint8>(color.g / (i + 1)),
            static_cast<Uint8>(color.b / (i + 1)),
            static_cast<Uint8>(255 / (i + 1))
        };
        drawText(text, x + i * 2, y + i * 2, hologramColor, largeFont);
    }
    
    // Main text with scan line effect
    float scanOffset = (SDL_GetTicks() / 10.0f);
    for (int i = 0; i < text.length(); i++) {
        float offset = sin((i * 20 + scanOffset) * M_PI / 180) * 2;
        drawText(std::string(1, text[i]), x + i * 30, y + static_cast<int>(offset), color, largeFont);
    }
}

void Game::spawnEnemy() {
    Enemy enemy;
    enemy.x = getRandomInt(50, 1150);
    enemy.y = -50;
    enemy.width = 30;
    enemy.height = 30;
    enemy.active = true;
    enemy.shootCooldown = 0;
    enemy.aiPatternTimer = 0;
    enemy.specialAbilityCooldown = 0;
    
    // Enhanced enemy spawning with categories
    int typeRoll = getRandomInt(1, 100);
    
    // SOTA enemies (State-of-the-Art) - appear at higher levels
    if (level >= 8 && typeRoll <= 15) {
        enemy.type = ENEMY_DIMENSIONAL;
        enemy.category = CATEGORY_SOTA;
        enemy.width = enemy.height = 90;
        enemy.maxHealth = enemy.health = 200;
        enemy.color = {255, 0, 255, 255}; // Magenta
        enemy.velocityY = 40 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Dimensional Entity: Phases through reality";
        
    } else if (level >= 7 && typeRoll <= 25) {
        enemy.type = ENEMY_GRAVITY;
        enemy.category = CATEGORY_SOTA;
        enemy.width = enemy.height = 70;
        enemy.maxHealth = enemy.health = 150;
        enemy.color = {100, 100, 255, 255}; // Blue
        enemy.velocityY = 60 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Gravity Manipulator: Warps space around it";
        
    } else if (level >= 6 && typeRoll <= 35) {
        enemy.type = ENEMY_PLASMA;
        enemy.category = CATEGORY_SOTA;
        enemy.width = enemy.height = 60;
        enemy.maxHealth = enemy.health = 120;
        enemy.color = {255, 100, 255, 255}; // Pink
        enemy.velocityY = 80 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Plasma Construct: Burns with cosmic energy";
        
    } else if (level >= 5 && typeRoll <= 45) {
        enemy.type = ENEMY_NANO;
        enemy.category = CATEGORY_SOTA;
        enemy.width = enemy.height = 40;
        enemy.maxHealth = enemy.health = 80;
        enemy.color = {0, 255, 255, 255}; // Cyan
        enemy.velocityY = 120 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Nanite Swarm: Self-repairing micro machines";
        
    } else if (level >= 4 && typeRoll <= 55) {
        enemy.type = ENEMY_CYBER;
        enemy.category = CATEGORY_SOTA;
        enemy.width = enemy.height = 55;
        enemy.maxHealth = enemy.health = 100;
        enemy.color = {0, 255, 0, 255}; // Green
        enemy.velocityY = 70 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Cybernetic Entity: Enhanced combat AI";
        
    // AIR enemies (Artificial Intelligence Research) - appear at mid levels
    } else if (level >= 4 && typeRoll <= 65) {
        enemy.type = ENEMY_QUANTUM;
        enemy.category = CATEGORY_AIR;
        enemy.width = enemy.height = 50;
        enemy.maxHealth = enemy.health = 60;
        enemy.color = {255, 255, 0, 255}; // Yellow
        enemy.velocityY = 90 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Quantum AI: Exists in multiple states";
        
    } else if (level >= 3 && typeRoll <= 75) {
        enemy.type = ENEMY_SWARM;
        enemy.category = CATEGORY_AIR;
        enemy.width = enemy.height = 35;
        enemy.maxHealth = enemy.health = 40;
        enemy.color = {255, 128, 0, 255}; // Dark orange
        enemy.velocityY = 110 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Swarm Intelligence: Coordinated attack patterns";
        
    } else if (level >= 3 && typeRoll <= 85) {
        enemy.type = ENEMY_ADAPTIVE;
        enemy.category = CATEGORY_AIR;
        enemy.width = enemy.height = 45;
        enemy.maxHealth = enemy.health = 50;
        enemy.color = {128, 255, 128, 255}; // Light green
        enemy.velocityY = 75 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Adaptive Learning: Learns from player patterns";
        
    } else if (level >= 2 && typeRoll <= 92) {
        enemy.type = ENEMY_PREDICTIVE;
        enemy.category = CATEGORY_AIR;
        enemy.width = enemy.height = 40;
        enemy.maxHealth = enemy.health = 30;
        enemy.color = {255, 192, 203, 255}; // Pink
        enemy.velocityY = 100 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Predictive AI: Forecasts player movement";
        
    } else if (level >= 2 && typeRoll <= 98) {
        enemy.type = ENEMY_NEURAL;
        enemy.category = CATEGORY_AIR;
        enemy.width = enemy.height = 38;
        enemy.maxHealth = enemy.health = 25;
        enemy.color = {255, 0, 128, 255}; // Rose
        enemy.velocityY = 105 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Neural Network: Processes combat data";
        
    // Tank-type enemies (high health and resistance)
    } else if (level >= 6 && typeRoll <= 15) {
        enemy.type = ENEMY_SIEGE_ENGINE;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 120;
        enemy.maxHealth = enemy.health = 500;
        enemy.color = {60, 60, 60, 255}; // Dark gray
        enemy.velocityY = 25 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Siege Engine: Massive armored cannon";
        
    } else if (level >= 5 && typeRoll <= 25) {
        enemy.type = ENEMY_FORTRESS;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 100;
        enemy.maxHealth = enemy.health = 400;
        enemy.color = {120, 120, 120, 255}; // Gray
        enemy.velocityY = 30 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Fortress: Defensive stronghold";
        
    } else if (level >= 5 && typeRoll <= 35) {
        enemy.type = ENEMY_ARMORED_DRONE;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 70;
        enemy.maxHealth = enemy.health = 250;
        enemy.color = {0, 150, 255, 255}; // Blue with shield
        enemy.velocityY = 45 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Armored Drone: Energy shield protected";
        
    } else if (level >= 4 && typeRoll <= 45) {
        enemy.type = ENEMY_HEAVY_CRUISER;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 90;
        enemy.maxHealth = enemy.health = 350;
        enemy.color = {100, 100, 100, 255}; // Reinforced armor
        enemy.velocityY = 35 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Heavy Cruiser: Armored warship";
        
    } else if (level >= 4 && typeRoll <= 55) {
        enemy.type = ENEMY_BATTLE_TANK;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 80;
        enemy.maxHealth = enemy.health = 300;
        enemy.color = {80, 80, 80, 255}; // Battle tank gray
        enemy.velocityY = 40 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Battle Tank: Standard armored unit";
        
    // Enhanced basic enemies
    } else if (level >= 5 && typeRoll <= 99) {
        enemy.type = ENEMY_BOSS;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 85;
        enemy.maxHealth = enemy.health = 150;
        enemy.color = {150, 0, 150, 255}; // Purple
        enemy.velocityY = 35 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Enhanced Boss: Elite combat unit";
        
    } else if (level >= 3 && typeRoll <= 100) {
        enemy.type = ENEMY_HEAVY;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 55;
        enemy.maxHealth = enemy.health = 80;
        enemy.color = {128, 0, 128, 255}; // Dark purple
        enemy.velocityY = 55 * difficultyMultiplier;
        enemy.canShoot = true;
        enemy.description = "Heavy Assault: Armored enemy unit";
        
    } else if (typeRoll <= 60) {
        enemy.type = ENEMY_FAST;
        enemy.category = CATEGORY_BASIC;
        enemy.width = enemy.height = 28;
        enemy.maxHealth = enemy.health = 2;
        enemy.color = {255, 165, 0, 255}; // Orange
        enemy.velocityY = 160 * difficultyMultiplier;
        enemy.canShoot = false;
        enemy.description = "Speed Demon: Lightning-fast attacker";
        
    } else {
        enemy.type = ENEMY_BASIC;
        enemy.category = CATEGORY_BASIC;
        enemy.maxHealth = enemy.health = 2;
        enemy.color = {255, 0, 0, 255}; // Red
        enemy.velocityY = 110 * difficultyMultiplier;
        enemy.canShoot = false;
        enemy.description = "Basic Drone: Standard enemy unit";
    }
    
    enemies.push_back(enemy);
}

void Game::spawnPowerup() {
    PowerUp powerup;
    powerup.x = getRandomInt(50, 1150);
    powerup.y = -30;
    powerup.width = powerup.height = 25;
    powerup.active = true;
    powerup.pulseTime = 0;
    powerup.scale = 1.0f;
    
    // Determine powerup type
    int typeRoll = getRandomInt(1, 100);
    if (typeRoll <= 20) {
        powerup.type = POWERUP_SPEED;
        powerup.color = {255, 255, 0, 255}; // Yellow
    } else if (typeRoll <= 40) {
        powerup.type = POWERUP_SHIELD;
        powerup.color = {0, 255, 255, 255}; // Cyan
    } else if (typeRoll <= 60) {
        powerup.type = POWERUP_MULTIPLIER;
        powerup.color = {0, 255, 0, 255}; // Green
    } else if (typeRoll <= 80) {
        powerup.type = POWERUP_TIME;
        powerup.color = {128, 0, 128, 255}; // Purple
    } else {
        powerup.type = POWERUP_WEAPON;
        powerup.color = {255, 0, 0, 255}; // Red
    }
    
    powerup.velocityY = 50;
    powerups.push_back(powerup);
}

void Game::enemyShoot(Enemy& enemy) {
    Projectile projectile;
    projectile.x = enemy.x;
    projectile.y = enemy.y + enemy.height/2;
    projectile.width = 4;
    projectile.height = 10;
    projectile.active = true;
    projectile.fromPlayer = false;
    projectile.damage = 15; // Base damage for enemy projectiles
    
    // Enhanced projectile patterns based on enemy type
    switch (enemy.category) {
        case CATEGORY_BASIC:
            // Basic enemy projectiles
            switch (enemy.type) {
                case ENEMY_BATTLE_TANK:
                    // Battle Tank - heavy cannon shot
                    projectile.velocityX = 0;
                    projectile.velocityY = 150;
                    projectile.color = {80, 80, 80, 255}; // Tank gray
                    projectile.damage = 40;
                    projectile.height = 20; // Larger projectile
                    break;
                    
                case ENEMY_HEAVY_CRUISER:
                    // Heavy Cruiser - rapid fire
                    projectile.velocityX = 0;
                    projectile.velocityY = 180;
                    projectile.color = {100, 100, 100, 255}; // Armor gray
                    projectile.damage = 35;
                    break;
                    
                case ENEMY_FORTRESS:
                    // Fortress - triple shot
                    for (int i = -1; i <= 1; i++) {
                        Projectile fortressProj = projectile;
                        fortressProj.velocityX = i * 50;
                        fortressProj.velocityY = 120;
                        fortressProj.color = {120, 120, 120, 255}; // Fortress gray
                        fortressProj.damage = 45;
                        projectiles.push_back(fortressProj);
                    }
                    return; // Don't add the original projectile
                    
                case ENEMY_ARMORED_DRONE:
                    // Armored Drone - shielded shot
                    projectile.velocityX = 0;
                    projectile.velocityY = 160;
                    projectile.color = {0, 150, 255, 255}; // Shield blue
                    projectile.damage = 30;
                    break;
                    
                case ENEMY_SIEGE_ENGINE:
                    // Siege Engine - massive cannon
                    projectile.velocityX = 0;
                    projectile.velocityY = 100;
                    projectile.color = {60, 60, 60, 255}; // Siege gray
                    projectile.damage = 60;
                    projectile.height = 30; // Very large projectile
                    break;
                    
                default:
                    // Regular basic enemy projectiles
                    projectile.velocityX = 0;
                    projectile.velocityY = 200;
                    projectile.color = {255, 0, 0, 255}; // Red
                    projectile.damage = 15;
                    break;
            }
            break;
            
        case CATEGORY_AIR:
            // AI Research category projectiles
            switch (enemy.type) {
                case ENEMY_NEURAL:
                    // Neural Network - spread shot
                    projectile.velocityX = getRandomFloat(-50, 50);
                    projectile.velocityY = 250;
                    projectile.color = {255, 0, 128, 255}; // Rose
                    projectile.damage = 20;
                    break;
                    
                case ENEMY_PREDICTIVE: {
                    // Predictive AI - aimed shot
                    float angle = atan2(player.y - enemy.y, player.x - enemy.x);
                    projectile.velocityX = cos(angle) * 220;
                    projectile.velocityY = sin(angle) * 220;
                    projectile.color = {255, 192, 203, 255}; // Pink
                    projectile.damage = 18;
                    break;
                }
                    
                case ENEMY_ADAPTIVE: {
                    // Adaptive Learning - tracking shot
                    projectile.velocityX = (player.x - enemy.x) * 0.1f;
                    projectile.velocityY = 200;
                    projectile.color = {128, 255, 128, 255}; // Light green
                    projectile.damage = 22;
                    break;
                }
                    
                case ENEMY_SWARM:
                    // Swarm Intelligence - coordinated shot
                    projectile.velocityX = sin(enemy.aiPatternTimer) * 100;
                    projectile.velocityY = 180;
                    projectile.color = {255, 128, 0, 255}; // Dark orange
                    projectile.damage = 16;
                    break;
                    
                case ENEMY_QUANTUM:
                    // Quantum AI - random burst
                    if (getRandomInt(1, 100) <= 50) {
                        // Create multiple projectiles
                        for (int i = -1; i <= 1; i++) {
                            Projectile burstProj = projectile;
                            burstProj.velocityX = i * 80;
                            burstProj.velocityY = 200;
                            projectiles.push_back(burstProj);
                        }
                        return; // Don't add the original projectile
                    }
                    projectile.velocityX = getRandomFloat(-100, 100);
                    projectile.velocityY = 200;
                    projectile.color = {255, 255, 0, 255}; // Yellow
                    projectile.damage = 25;
                    break;
            }
            break;
            
        case CATEGORY_SOTA:
            // State-of-the-Art category projectiles
            switch (enemy.type) {
                case ENEMY_CYBER:
                    // Cybernetic Entity - precision shot
                    projectile.velocityX = 0;
                    projectile.velocityY = 300;
                    projectile.color = {0, 255, 0, 255}; // Green
                    projectile.damage = 30;
                    break;
                    
                case ENEMY_NANO:
                    // Nanite Swarm - cloud of projectiles
                    for (int i = 0; i < 3; i++) {
                        Projectile nanoProj = projectile;
                        nanoProj.velocityX = getRandomFloat(-30, 30);
                        nanoProj.velocityY = 150 + i * 50;
                        nanoProj.color = {0, 255, 255, 255}; // Cyan
                        nanoProj.damage = 12;
                        projectiles.push_back(nanoProj);
                    }
                    return; // Don't add the original projectile
                    
                case ENEMY_PLASMA:
                    // Plasma Construct - charged shot
                    projectile.velocityX = 0;
                    projectile.velocityY = 180;
                    projectile.color = {255, 100, 255, 255}; // Pink
                    projectile.damage = 35;
                    projectile.height = 15; // Larger projectile
                    break;
                    
                case ENEMY_GRAVITY:
                    // Gravity Manipulator - curved projectile
                    projectile.velocityX = sin(enemy.aiPatternTimer) * 50;
                    projectile.velocityY = 160;
                    projectile.color = {100, 100, 255, 255}; // Blue
                    projectile.damage = 28;
                    break;
                    
                case ENEMY_DIMENSIONAL:
                    // Dimensional Entity - phased projectile
                    projectile.velocityX = cos(enemy.aiPatternTimer * 2) * 80;
                    projectile.velocityY = 140;
                    projectile.color = {255, 0, 255, 255}; // Magenta
                    projectile.damage = 40;
                    break;
            }
            break;
    }
    
    projectiles.push_back(projectile);
}

void Game::playerShoot() {
    // Create projectiles based on weapon level
    int projectileCount = std::min(player.weaponLevel, 5);
    
    for (int i = 0; i < projectileCount; i++) {
        Projectile projectile;
        projectile.x = player.x;
        projectile.y = player.y - player.height/2;
        projectile.width = 4;
        projectile.height = 20;
        projectile.active = true;
        projectile.fromPlayer = true;
        projectile.damage = 10 * player.weaponLevel;
        projectile.color = {0, 255, 255, 255};
        
        // Calculate spread for multiple projectiles
        if (projectileCount > 1) {
            float spreadAngle = (i - (projectileCount - 1) / 2.0f) * 0.1f;
            projectile.velocityX = sin(spreadAngle) * 500;
            projectile.velocityY = -cos(spreadAngle) * 500;
        } else {
            projectile.velocityX = 0;
            projectile.velocityY = -500;
        }
        
        projectiles.push_back(projectile);
    }
    
    // Set cooldown
    player.weaponCooldown = 0.2f / player.weaponLevel;
    
    // Play shoot sound
    playSound(soundShoot);
}

void Game::createExplosion(float x, float y, int size) {
    int particleCount = size * 20;
    
    for (int i = 0; i < particleCount; i++) {
        Particle particle;
        particle.x = x;
        particle.y = y;
        particle.width = particle.height = getRandomInt(2, 5);
        particle.color = {
            static_cast<Uint8>(255),
            static_cast<Uint8>(getRandomInt(100, 255)),
            0,
            255
        };
        particle.velocityX = getRandomFloat(-200, 200);
        particle.velocityY = getRandomFloat(-200, 200);
        particle.lifetime = particle.maxLifetime = getRandomFloat(0.5f, 2.0f);
        particle.active = true;
        particles.push_back(particle);
    }
    
    // Create visual effect
    VisualEffect effect;
    effect.x = x;
    effect.y = y;
    effect.radius = 10;
    effect.color = {255, 200, 0, 255};
    effect.lifetime = effect.maxLifetime = 1.0f;
    effect.type = "explosion";
    visualEffects.push_back(effect);
    
    // Play explosion sound
    playSound(soundExplosion);
}

void Game::createShieldEffect(float x, float y) {
    VisualEffect effect;
    effect.x = x;
    effect.y = y;
    effect.radius = 30;
    effect.color = {0, 255, 255, 255};
    effect.lifetime = effect.maxLifetime = 2.0f;
    effect.type = "shield";
    visualEffects.push_back(effect);
}

void Game::createWeaponBurst(float x, float y) {
    for (int i = 0; i < 8; i++) {
        float angle = i * M_PI / 4;
        Particle particle;
        particle.x = x;
        particle.y = y;
        particle.width = particle.height = 5;
        particle.color = {255, 0, 0, 255};
        particle.velocityX = cos(angle) * 300;
        particle.velocityY = sin(angle) * 300;
        particle.lifetime = particle.maxLifetime = 1.0f;
        particle.active = true;
        particles.push_back(particle);
    }
}

void Game::checkCollisions() {
    // Check enemy collisions with player
    for (auto& enemy : enemies) {
        if (!enemy.active || !player.active) continue;
        
        if (checkCollision(player, enemy)) {
            if (!player.shieldActive) {
                lives--;
                createExplosion(enemy.x + enemy.width/2, enemy.y + enemy.height/2);
                
                if (lives <= 0) {
                    gameOver();
                }
            } else {
                // Shield absorbs the hit
                createShieldEffect(player.x, player.y);
                playSound(soundHit);
            }
            
            enemy.active = false;
        }
    }
    
    // Check powerup collisions with player
    for (auto& powerup : powerups) {
        if (!powerup.active || !player.active) continue;
        
        if (checkCollision(player, powerup)) {
            applyPowerUp(powerup.type);
            createExplosion(powerup.x + powerup.width/2, powerup.y + powerup.height/2, 2);
            playSound(soundPowerup);
            powerup.active = false;
        }
    }
    
    // Check projectile collisions
    for (auto& projectile : projectiles) {
        if (!projectile.active) continue;
        
        // Player projectiles vs enemies
        if (projectile.fromPlayer) {
            for (auto& enemy : enemies) {
                if (!enemy.active) continue;
                
                GameObject projectileObj = {
                    projectile.x, projectile.y,
                    projectile.width, projectile.height,
                    projectile.color, 0, 0, 0, 255, true, false
                };
                
                if (checkCollision(projectileObj, enemy)) {
                    enemy.health -= projectile.damage;
                    projectile.active = false;
                    
                    if (enemy.health <= 0) {
                        enemy.active = false;
                        score += 10 * level;
                        createExplosion(enemy.x + enemy.width/2, enemy.y + enemy.height/2);
                    }
                }
            }
        }
        // Enemy projectiles vs player
        else {
            if (checkCollision(projectile, player)) {
                if (!player.shieldActive) {
                    lives--;
                    createExplosion(player.x, player.y);
                    
                    if (lives <= 0) {
                        gameOver();
                    }
                } else {
                    createShieldEffect(player.x, player.y);
                }
                
                projectile.active = false;
                playSound(soundHit);
            }
        }
    }
}

void Game::applyPowerUp(PowerUpType type) {
    switch (type) {
        case POWERUP_SPEED:
            player.speedMultiplier = 2.0f;
            // Reset after 10 seconds
            for (auto& particle : particles) {
                if (particle.active && particle.lifetime > 8.0f) {
                    particle.lifetime = 8.0f;
                }
            }
            break;
            
        case POWERUP_SHIELD:
            player.shieldActive = true;
            player.shieldTime = 10.0f;
            createShieldEffect(player.x, player.y);
            break;
            
        case POWERUP_MULTIPLIER:
            score += 500 * level;
            break;
            
        case POWERUP_TIME:
            timeRemaining = std::min(timeRemaining + 30.0f, 120.0f);
            break;
            
        case POWERUP_WEAPON:
            player.weaponLevel = std::min(player.weaponLevel + 1, 5);
            createWeaponBurst(player.x, player.y);
            break;
    }
}

void Game::startGame() {
    currentState = STATE_PLAYING;
    resetGame();
}

void Game::pauseGame() {
    if (currentState == STATE_PLAYING) {
        currentState = STATE_PAUSED;
    }
}

void Game::resumeGame() {
    if (currentState == STATE_PAUSED) {
        currentState = STATE_PLAYING;
    }
}

void Game::gameOver() {
    currentState = STATE_GAME_OVER;
    saveHighScore("PLAYER");
    updateHighScores();
}

void Game::resetGame() {
    score = 0;
    lives = 3;
    timeRemaining = 120.0f;
    level = 1;
    difficultyMultiplier = 1.0f;
    player.x = 575.0f;
    player.y = 700.0f;
    player.velocityX = 0.0f;
    player.velocityY = 0.0f;
    player.shieldActive = false;
    player.shieldTime = 0.0f;
    player.speedMultiplier = 1.0f;
    player.weaponLevel = 1;
    player.weaponCooldown = 0.0f;
    
    enemies.clear();
    powerups.clear();
    particles.clear();
    projectiles.clear();
    visualEffects.clear();
    
    lastEnemySpawn = SDL_GetTicks();
    lastPowerupSpawn = SDL_GetTicks();
}

void Game::initMenu() {
    menuButtons.clear();
    
    // Main menu buttons
    Button playButton;
    playButton.text = "PLAY";
    playButton.x = 500;
    playButton.y = 300;
    playButton.width = 200;
    playButton.height = 50;
    playButton.color = {0, 255, 0, 255};
    playButton.hoverColor = {0, 255, 100, 255};
    menuButtons.push_back(playButton);

    Button editorButton;
    editorButton.text = "WORLD EDITOR";
    editorButton.x = 500;
    editorButton.y = 370;
    editorButton.width = 200;
    editorButton.height = 50;
    editorButton.color = {255, 0, 255, 255};
    editorButton.hoverColor = {255, 100, 255, 255};
    menuButtons.push_back(editorButton);

    Button projectShowcaseButton;
    projectShowcaseButton.text = "PROJECT SHOWCASE";
    projectShowcaseButton.x = 500;
    projectShowcaseButton.y = 440;
    projectShowcaseButton.width = 280;
    projectShowcaseButton.height = 50;
    projectShowcaseButton.color = {0, 255, 255, 255};
    projectShowcaseButton.hoverColor = {100, 255, 255, 255};
    menuButtons.push_back(projectShowcaseButton);
    
    Button highScoresButton;
    highScoresButton.text = "HIGH SCORES";
    highScoresButton.x = 500;
    highScoresButton.y = 510;
    highScoresButton.width = 200;
    highScoresButton.height = 50;
    highScoresButton.color = {255, 255, 0, 255};
    highScoresButton.hoverColor = {255, 255, 100, 255};
    menuButtons.push_back(highScoresButton);
    
    Button quitButton;
    quitButton.text = "QUIT";
    quitButton.x = 500;
    quitButton.y = 580;
    quitButton.width = 200;
    quitButton.height = 50;
    quitButton.color = {255, 0, 0, 255};
    quitButton.hoverColor = {255, 100, 0, 255};
    menuButtons.push_back(quitButton);
}

void Game::initAIRCategoryMenu() {
    menuButtons.clear();
    
    Button backButton;
    backButton.text = "← BACK";
    backButton.x = 50;
    backButton.y = 50;
    backButton.width = 100;
    backButton.height = 40;
    backButton.color = {255, 0, 0, 255};
    backButton.hoverColor = {255, 100, 0, 255};
    menuButtons.push_back(backButton);
    
    Button neuralButton;
    neuralButton.text = "NEURAL NETWORK";
    neuralButton.x = 400;
    neuralButton.y = 200;
    neuralButton.width = 400;
    neuralButton.height = 60;
    neuralButton.color = {255, 0, 128, 255};
    neuralButton.hoverColor = {255, 100, 178, 255};
    menuButtons.push_back(neuralButton);
    
    Button predictiveButton;
    predictiveButton.text = "PREDICTIVE AI";
    predictiveButton.x = 400;
    predictiveButton.y = 280;
    predictiveButton.width = 400;
    predictiveButton.height = 60;
    predictiveButton.color = {255, 192, 203, 255};
    predictiveButton.hoverColor = {255, 212, 223, 255};
    menuButtons.push_back(predictiveButton);
    
    Button adaptiveButton;
    adaptiveButton.text = "ADAPTIVE LEARNING";
    adaptiveButton.x = 400;
    adaptiveButton.y = 360;
    adaptiveButton.width = 400;
    adaptiveButton.height = 60;
    adaptiveButton.color = {128, 255, 128, 255};
    adaptiveButton.hoverColor = {178, 255, 178, 255};
    menuButtons.push_back(adaptiveButton);
    
    Button swarmButton;
    swarmButton.text = "SWARM INTELLIGENCE";
    swarmButton.x = 400;
    swarmButton.y = 440;
    swarmButton.width = 400;
    swarmButton.height = 60;
    swarmButton.color = {255, 128, 0, 255};
    swarmButton.hoverColor = {255, 178, 100, 255};
    menuButtons.push_back(swarmButton);
    
    Button quantumButton;
    quantumButton.text = "QUANTUM AI";
    quantumButton.x = 400;
    quantumButton.y = 520;
    quantumButton.width = 400;
    quantumButton.height = 60;
    quantumButton.color = {255, 255, 0, 255};
    quantumButton.hoverColor = {255, 255, 100, 255};
    menuButtons.push_back(quantumButton);
}

void Game::initSOTACategoryMenu() {
    menuButtons.clear();
    
    Button backButton;
    backButton.text = "← BACK";
    backButton.x = 50;
    backButton.y = 50;
    backButton.width = 100;
    backButton.height = 40;
    backButton.color = {255, 0, 0, 255};
    backButton.hoverColor = {255, 100, 0, 255};
    menuButtons.push_back(backButton);
    
    Button cyberButton;
    cyberButton.text = "CYBERNETIC ENTITY";
    cyberButton.x = 400;
    cyberButton.y = 200;
    cyberButton.width = 400;
    cyberButton.height = 60;
    cyberButton.color = {0, 255, 0, 255};
    cyberButton.hoverColor = {100, 255, 100, 255};
    menuButtons.push_back(cyberButton);
    
    Button nanoButton;
    nanoButton.text = "NANITE SWARM";
    nanoButton.x = 400;
    nanoButton.y = 280;
    nanoButton.width = 400;
    nanoButton.height = 60;
    nanoButton.color = {0, 255, 255, 255};
    nanoButton.hoverColor = {100, 255, 255, 255};
    menuButtons.push_back(nanoButton);
    
    Button plasmaButton;
    plasmaButton.text = "PLASMA CONSTRUCT";
    plasmaButton.x = 400;
    plasmaButton.y = 360;
    plasmaButton.width = 400;
    plasmaButton.height = 60;
    plasmaButton.color = {255, 100, 255, 255};
    plasmaButton.hoverColor = {255, 150, 255, 255};
    menuButtons.push_back(plasmaButton);
    
    Button gravityButton;
    gravityButton.text = "GRAVITY MANIPULATOR";
    gravityButton.x = 400;
    gravityButton.y = 440;
    gravityButton.width = 400;
    gravityButton.height = 60;
    gravityButton.color = {100, 100, 255, 255};
    gravityButton.hoverColor = {150, 150, 255, 255};
    menuButtons.push_back(gravityButton);
    
    Button dimensionalButton;
    dimensionalButton.text = "DIMENSIONAL ENTITY";
    dimensionalButton.x = 400;
    dimensionalButton.y = 520;
    dimensionalButton.width = 400;
    dimensionalButton.height = 60;
    dimensionalButton.color = {255, 0, 255, 255};
    dimensionalButton.hoverColor = {255, 100, 255, 255};
    menuButtons.push_back(dimensionalButton);
}

void Game::initProjectShowcaseMenu() {
    menuButtons.clear();
    
    Button backButton;
    backButton.text = "← BACK";
    backButton.x = 50;
    backButton.y = 50;
    backButton.width = 100;
    backButton.height = 40;
    backButton.color = {255, 0, 0, 255};
    backButton.hoverColor = {255, 100, 0, 255};
    menuButtons.push_back(backButton);
}

Game::Button* Game::getClickedButton() {
    for (auto& button : menuButtons) {
        if (button.hovered && button.clicked) {
            button.clicked = false;
            return &button;
        }
    }
    return nullptr;
}

void Game::saveHighScore(const std::string& name) {
    highScores.push_back({name, score});
    updateHighScores();
    
    // Save to file
    std::ofstream file("highscores.txt");
    if (file.is_open()) {
        for (const auto& score : highScores) {
            file << score.first << " " << score.second << "\n";
        }
        file.close();
    }
}

void Game::loadHighScores() {
    highScores.clear();
    
    // Load from file
    std::ifstream file("highscores.txt");
    if (file.is_open()) {
        std::string name;
        int score;
        while (file >> name >> score) {
            highScores.push_back({name, score});
        }
        file.close();
    }
    
    // Sort high scores
    std::sort(highScores.begin(), highScores.end(), 
        [](const auto& a, const auto& b) { return a.second > b.second; });
}

void Game::updateHighScores() {
    // Keep only top 10 scores
    if (highScores.size() > 10) {
        highScores.resize(10);
    }
    
    // Sort high scores
    std::sort(highScores.begin(), highScores.end(), 
        [](const auto& a, const auto& b) { return a.second > b.second; });
}

void Game::createBackgroundTexture() {
    // Create a procedural background
    SDL_Surface* surface = SDL_CreateRGBSurface(0, 1200, 800, 32, 0, 0, 0, 0);
    if (surface == nullptr) {
        SDL_Log("Unable to create surface! SDL Error: %s", SDL_GetError());
        return;
    }
    
    // Fill with dark blue
    SDL_FillRect(surface, nullptr, SDL_MapRGB(surface->format, 5, 5, 15));
    
    // Add grid pattern
    for (int x = 0; x < 1200; x += 50) {
        for (int y = 0; y < 800; y += 50) {
            if ((x + y) % 100 == 0) {
                SDL_Rect rect = {x, y, 50, 50};
                SDL_FillRect(surface, &rect, SDL_MapRGB(surface->format, 20, 20, 40));
            }
        }
    }
    
    // Create texture from surface
    backgroundTexture = SDL_CreateTextureFromSurface(renderer, surface);
    if (backgroundTexture == nullptr) {
        SDL_Log("Unable to create texture from surface! SDL Error: %s", SDL_GetError());
    }
    
    SDL_FreeSurface(surface);
}

void Game::createStarfieldTexture() {
    // Create starfield surface
    SDL_Surface* surface = SDL_CreateRGBSurface(0, 1200, 800, 32, 0, 0, 0, 0);
    if (surface == nullptr) {
        SDL_Log("Unable to create surface! SDL Error: %s", SDL_GetError());
        return;
    }
    
    // Fill with black
    SDL_FillRect(surface, nullptr, SDL_MapRGB(surface->format, 0, 0, 0));
    
    // Add stars
    for (int i = 0; i < 200; i++) {
        int x = getRandomInt(0, 1200);
        int y = getRandomInt(0, 800);
        int brightness = getRandomInt(100, 255);
        SDL_Rect star = {x, y, 1, 1};
        SDL_FillRect(surface, &star, SDL_MapRGB(surface->format, brightness, brightness, brightness));
    }
    
    // Create texture from surface
    starfieldTexture = SDL_CreateTextureFromSurface(renderer, surface);
    if (starfieldTexture == nullptr) {
        SDL_Log("Unable to create texture from surface! SDL Error: %s", SDL_GetError());
    }
    
    SDL_FreeSurface(surface);
}

void Game::loadSounds() {
    // Note: In a real implementation, you would load actual sound files
    // For now, we'll just initialize the variables
    soundExplosion = nullptr;
    soundPowerup = nullptr;
    soundShoot = nullptr;
    soundHit = nullptr;
    backgroundMusic = nullptr;
    
    // Try to load sounds (would need actual sound files)
    /*
    soundExplosion = Mix_LoadWAV("data/explosion.wav");
    soundPowerup = Mix_LoadWAV("data/powerup.wav");
    soundShoot = Mix_LoadWAV("data/shoot.wav");
    soundHit = Mix_LoadWAV("data/hit.wav");
    backgroundMusic = Mix_LoadMUS("data/background.mp3");
    
    if (backgroundMusic) {
        Mix_PlayMusic(backgroundMusic, -1);
    }
    */
}

void Game::playSound(Mix_Chunk* sound) {
    if (sound) {
        Mix_PlayChannel(-1, sound, 0);
    }
}

void Game::cleanup() {
    // Clean up textures
    if (backgroundTexture) {
        SDL_DestroyTexture(backgroundTexture);
        backgroundTexture = nullptr;
    }
    
    if (starfieldTexture) {
        SDL_DestroyTexture(starfieldTexture);
        starfieldTexture = nullptr;
    }
    
    // Clean up fonts
    if (font) {
        TTF_CloseFont(font);
        font = nullptr;
    }
    
    if (largeFont) {
        TTF_CloseFont(largeFont);
        largeFont = nullptr;
    }
    
    // Clean up renderer
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    
    // Clean up window
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    
    // Clean up sounds
    if (soundExplosion) {
        Mix_FreeChunk(soundExplosion);
        soundExplosion = nullptr;
    }
    
    if (soundPowerup) {
        Mix_FreeChunk(soundPowerup);
        soundPowerup = nullptr;
    }
    
    if (soundShoot) {
        Mix_FreeChunk(soundShoot);
        soundShoot = nullptr;
    }
    
    if (soundHit) {
        Mix_FreeChunk(soundHit);
        soundHit = nullptr;
    }
    
    if (backgroundMusic) {
        Mix_FreeMusic(backgroundMusic);
        backgroundMusic = nullptr;
    }
    
    // Quit SDL subsystems
    Mix_Quit();
    TTF_Quit();
    SDL_Quit();
}

int Game::getRandomInt(int min, int max) {
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

float Game::getRandomFloat(float min, float max) {
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
}

bool Game::checkCollision(const GameObject& a, const GameObject& b) {
    return a.x < b.x + b.width &&
           a.x + a.width > b.x &&
           a.y < b.y + b.height &&
           a.y + a.height > b.y;
}

bool Game::checkCircleCollision(float x1, float y1, float r1, float x2, float y2, float r2) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float distance = sqrt(dx * dx + dy * dy);
    return distance < r1 + r2;
}

void Game::drawEditStylePreview() {
    // Draw visual indicators for the current edit style
    int centerX = input.mouseX;
    int centerY = input.mouseY;
    int radius = static_cast<int>(brushSize * gridSize);
    
    switch (currentEditStyle) {
        case STYLE_TECHNO:
            // Draw circuit-like pattern
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 50);
            for (int i = 0; i < 8; i++) {
                float angle = i * M_PI / 4;
                int x = centerX + static_cast<int>(cos(angle) * radius);
                int y = centerY + static_cast<int>(sin(angle) * radius);
                SDL_RenderDrawLine(renderer, centerX, centerY, x, y);
            }
            break;
            
        case STYLE_ORGANIC:
            // Draw organic tendrils
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 50);
            for (int i = 0; i < 6; i++) {
                float angle = i * M_PI / 3 + editAnimationTime;
                float length = radius * (0.7f + 0.3f * sin(editAnimationTime * 2 + i));
                int x = centerX + static_cast<int>(cos(angle) * length);
                int y = centerY + static_cast<int>(sin(angle) * length);
                SDL_RenderDrawLine(renderer, centerX, centerY, x, y);
            }
            break;
            
        case STYLE_GEOMETRIC:
            // Draw geometric pattern
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 50);
            for (int i = 0; i < 4; i++) {
                float angle = i * M_PI / 2;
                int x = centerX + static_cast<int>(cos(angle) * radius);
                int y = centerY + static_cast<int>(sin(angle) * radius);
                int next = (i + 1) % 4;
                int x2 = centerX + static_cast<int>(cos(next * M_PI / 2) * radius);
                int y2 = centerY + static_cast<int>(sin(next * M_PI / 2) * radius);
                SDL_RenderDrawLine(renderer, x, y, x2, y2);
            }
            break;
            
        case STYLE_CHAOTIC:
            // Draw chaotic pattern
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 50);
            for (int i = 0; i < 12; i++) {
                float angle = i * M_PI / 6 + sin(editAnimationTime * 3 + i) * 0.5f;
                float length = radius * (0.5f + 0.5f * abs(sin(editAnimationTime * 2 + i)));
                int x = centerX + static_cast<int>(cos(angle) * length);
                int y = centerY + static_cast<int>(sin(angle) * length);
                SDL_RenderDrawLine(renderer, centerX, centerY, x, y);
            }
            break;
            
        case STYLE_HARMONIC:
            // Draw harmonic pattern
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 50);
            for (int i = 0; i < 8; i++) {
                float angle = i * M_PI / 4;
                float length = radius * (0.6f + 0.4f * cos(editAnimationTime * 2 + i * 0.5f));
                int x = centerX + static_cast<int>(cos(angle) * length);
                int y = centerY + static_cast<int>(sin(angle) * length);
                SDL_RenderDrawLine(renderer, centerX, centerY, x, y);
            }
            break;
            
        default:
            // Natural style - no special preview
            break;
    }
}

void Game::drawPalette() {
    // Draw color palette
    int paletteX = 950;
    int paletteY = 50;
    int paletteSize = 30;
    int spacing = 5;
    
    drawText("Color Palette:", paletteX, paletteY - 20, {255, 255, 255, 255});
    
    for (size_t i = 0; i < palette.size(); i++) {
        int x = paletteX + (i % 5) * (paletteSize + spacing);
        int y = paletteY + (i / 5) * (paletteSize + spacing);
        
        // Draw color box
        SDL_SetRenderDrawColor(renderer, palette[i].r, palette[i].g, palette[i].b, palette[i].a);
        SDL_Rect colorRect = {x, y, paletteSize, paletteSize};
        SDL_RenderFillRect(renderer, &colorRect);
        
        // Draw border for selected color
        if (i == selectedPaletteIndex) {
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            SDL_Rect borderRect = {x - 2, y - 2, paletteSize + 4, paletteSize + 4};
            SDL_RenderDrawRect(renderer, &borderRect);
        }
    }
}

void Game::drawEditTools() {
    // Draw edit tools panel
    int toolsX = 950;
    int toolsY = 250;
    int toolSize = 40;
    int spacing = 5;
    
    drawText("Edit Tools:", toolsX, toolsY - 20, {255, 255, 255, 255});
    
    // Define tools
    std::vector<std::string> tools = {
        "PLACE", "ERASE", "EYEDROPPER", "MOVE", "ROTATE",
        "PAINT", "FILL", "MIRROR", "PATTERN", "SCULPT"
    };
    
    for (size_t i = 0; i < tools.size(); i++) {
        int x = toolsX + (i % 2) * (toolSize + spacing);
        int y = toolsY + (i / 2) * (toolSize + spacing);
        
        // Draw tool background
        SDL_Color toolColor = (tools[i] == currentEditTool) ?
            SDL_Color{0, 255, 0, 100} : SDL_Color{100, 100, 100, 100};
        SDL_SetRenderDrawColor(renderer, toolColor.r, toolColor.g, toolColor.b, toolColor.a);
        SDL_Rect toolRect = {x, y, toolSize, toolSize};
        SDL_RenderFillRect(renderer, &toolRect);
        
        // Draw tool border
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &toolRect);
        
        // Draw tool text
        drawText(tools[i].substr(0, 1), x + 15, y + 15, {255, 255, 255, 255});
    }
}

void Game::drawEditHints() {
    // Draw contextual edit hints
    int hintX = 20;
    int hintY = 500;
    
    drawText("Edit Hints:", hintX, hintY, {255, 255, 255, 255});
    
    // Context-sensitive hints based on current mode
    switch (currentEditMode) {
        case EDIT_PLACE:
            drawText("• Left click: Place tiles", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Remove tiles", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case ERASE:
            drawText("• Left click: Erase tiles", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Hold Shift: Erase area", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case EYEDROPPER:
            drawText("• Left click: Sample color", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Sample tile", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case MOVE:
            drawText("• Left click: Select area", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Drag: Move selection", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case ROTATE:
            drawText("• Left click: Select area", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Drag: Rotate selection", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case PAINT:
            drawText("• Left click: Paint tiles", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Hold Shift: Flood fill", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case FILL:
            drawText("• Left click: Fill connected", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Fill all", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case MIRROR:
            drawText("• Left click: Set mirror axis", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Clear axis", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case PATTERN:
            drawText("• Left click: Generate pattern", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Randomize", hintX, hintY + 50, {200, 200, 200, 255});
            break;
            
        case SCULPT:
            drawText("• Left click: Raise terrain", hintX, hintY + 25, {200, 200, 200, 255});
            drawText("• Right click: Lower terrain", hintX, hintY + 50, {200, 200, 200, 255});
            break;
    }
}

void Game::createBrushPattern(int centerX, int centerY) {
    // Create circular brush pattern
    int radius = static_cast<int>(brushSize);
    
    for (int y = -radius; y <= radius; y++) {
        for (int x = -radius; x <= radius; x++) {
            if (x * x + y * y <= radius * radius) {
                int gridX = centerX + x;
                int gridY = centerY + y;
                
                if (gridX >= 0 && gridX < worldData[0].size() &&
                    gridY >= 0 && gridY < worldData.size()) {
                    setTileAt(gridX, gridY, static_cast<TileType>(selectedTileType));
                }
            }
        }
    }
}

void Game::createSpiralPattern(int centerX, int centerY) {
    // Create spiral brush pattern
    int maxRadius = static_cast<int>(brushSize * 2);
    int spiralPoints = static_cast<int>(brushSize * 10);
    
    for (int i = 0; i < spiralPoints; i++) {
        float angle = i * 0.5f;
        float radius = (i / static_cast<float>(spiralPoints)) * maxRadius;
        
        int x = static_cast<int>(centerX + cos(angle) * radius);
        int y = static_cast<int>(centerY + sin(angle) * radius);
        
        if (x >= 0 && x < worldData[0].size() && y >= 0 && y < worldData.size()) {
            setTileAt(x, y, static_cast<TileType>(selectedTileType));
        }
    }
}

void Game::generateRandomPattern() {
    // Generate random pattern around mouse position
    int patternSize = static_cast<int>(brushSize * 3);
    int density = static_cast<int>(brushDensity * 10);
    
    for (int y = -patternSize; y <= patternSize; y++) {
        for (int x = -patternSize; x <= patternSize; x++) {
            if (getRandomInt(1, 10) <= density) {
                int gridX = (input.mouseX / gridSize) + x;
                int gridY = (input.mouseY / gridSize) + y;
                
                if (gridX >= 0 && gridX < worldData[0].size() &&
                    gridY >= 0 && gridY < worldData.size()) {
                    setTileAt(gridX, gridY, static_cast<TileType>(selectedTileType));
                }
            }
        }
    }
}

void Game::createGradientPattern(int centerX, int centerY) {
    // Create gradient brush pattern
    int gradientSize = static_cast<int>(brushSize * 2);
    
    for (int y = -gradientSize; y <= gradientSize; y++) {
        for (int x = -gradientSize; x <= gradientSize; x++) {
            float distance = sqrt(x * x + y * y);
            float normalizedDistance = distance / gradientSize;
            
            if (normalizedDistance <= 1.0f) {
                int gridX = centerX + x;
                int gridY = centerY + y;
                
                if (gridX >= 0 && gridX < worldData[0].size() &&
                    gridY >= 0 && gridY < worldData.size()) {
                    // Apply gradient effect based on distance
                    if (getRandomFloat(0, 1) > normalizedDistance) {
                        setTileAt(gridX, gridY, static_cast<TileType>(selectedTileType));
                    }
                }
            }
        }
    }
}

void Game::createWavePattern(int centerX, int centerY) {
    // Create wave brush pattern
    int waveSize = static_cast<int>(brushSize * 2);
    int wavePoints = static_cast<int>(brushSize * 8);
    
    for (int i = 0; i < wavePoints; i++) {
        float angle = (i / static_cast<float>(wavePoints)) * 2 * M_PI;
        float waveOffset = sin(angle * 3 + editAnimationTime * 5) * brushSize;
        
        int x = static_cast<int>(centerX + cos(angle) * (brushSize + waveOffset));
        int y = static_cast<int>(centerY + sin(angle) * (brushSize + waveOffset));
        
        if (x >= 0 && x < worldData[0].size() && y >= 0 && y < worldData.size()) {
            setTileAt(x, y, static_cast<TileType>(selectedTileType));
        }
    }
}

void Game::saveEditState() {
    // Save current edit state to history
    std::vector<int> state;
    for (size_t y = 0; y < worldData.size(); y++) {
        for (size_t x = 0; x < worldData[y].size(); x++) {
            state.push_back(worldData[y][x]);
        }
    }
    
    editHistory.push_back(state);
    
    // Limit history size
    if (editHistory.size() > maxHistorySize) {
        editHistory.erase(editHistory.begin());
    }
}

void Game::undoEdit() {
    // Undo last edit
    if (editHistory.size() > 1) {
        editHistory.pop_back(); // Remove current state
        
        // Restore previous state
        size_t index = 0;
        for (size_t y = 0; y < worldData.size(); y++) {
            for (size_t x = 0; x < worldData[y].size(); x++) {
                if (index < editHistory.back().size()) {
                    worldData[y][x] = editHistory.back()[index];
                    index++;
                }
            }
        }
    }
}

void Game::redoEdit() {
    // Redo last edit (placeholder for future implementation)
    // This would require storing future states after undo
}

void Game::updateEditingFeatures(float deltaTime) {
    // Update editing-specific features
    editAnimationTime += deltaTime;
    
    // Handle brush size adjustment
    if (input.brushSizeUp) {
        brushSize = std::min(brushSize + 0.1f, 5.0f);
        input.brushSizeUp = false;
    }
    
    if (input.brushSizeDown) {
        brushSize = std::max(brushSize - 0.1f, 0.5f);
        input.brushSizeDown = false;
    }
    
    // Handle mouse wheel brush size adjustment
    if (input.mouseWheelUp) {
        brushSize = std::min(brushSize + 0.2f, 5.0f);
        input.mouseWheelUp = false;
    }
    
    if (input.mouseWheelDown) {
        brushSize = std::max(brushSize - 0.2f, 0.5f);
        input.mouseWheelDown = false;
    }
    
    // Handle undo/redo
    if (input.undoEdit) {
        undoEdit();
        input.undoEdit = false;
    }
    
    if (input.redoEdit) {
        redoEdit();
        input.redoEdit = false;
    }
    
    // Handle tool cycling
    if (input.cycleTool) {
        // Cycle through edit modes
        switch (currentEditMode) {
            case EDIT_PLACE: currentEditMode = ERASE; break;
            case ERASE: currentEditMode = EYEDROPPER; break;
            case EYEDROPPER: currentEditMode = MOVE; break;
            case MOVE: currentEditMode = ROTATE; break;
            case ROTATE: currentEditMode = PAINT; break;
            case PAINT: currentEditMode = FILL; break;
            case FILL: currentEditMode = MIRROR; break;
            case MIRROR: currentEditMode = PATTERN; break;
            case PATTERN: currentEditMode = SCULPT; break;
            case SCULPT: currentEditMode = EDIT_PLACE; break;
        }
        
        // Update current edit tool string
        switch (currentEditMode) {
            case EDIT_PLACE: currentEditTool = "PLACE"; break;
            case ERASE: currentEditTool = "ERASE"; break;
            case EYEDROPPER: currentEditTool = "EYEDROPPER"; break;
            case MOVE: currentEditTool = "MOVE"; break;
            case ROTATE: currentEditTool = "ROTATE"; break;
            case PAINT: currentEditTool = "PAINT"; break;
            case FILL: currentEditTool = "FILL"; break;
            case MIRROR: currentEditTool = "MIRROR"; break;
            case PATTERN: currentEditTool = "PATTERN"; break;
            case SCULPT: currentEditTool = "SCULPT"; break;
        }
        
        input.cycleTool = false;
    }
    
    // Handle help toggle
    if (input.toggleHelp) {
        showEditHints = !showEditHints;
        input.toggleHelp = false;
    }
    
    // Handle save/load
    if (input.saveWorld) {
        saveWorldToFile();
        input.saveWorld = false;
    }
    
    if (input.loadWorld) {
        loadWorldFromFile();
        input.loadWorld = false;
    }
    
    // Handle edit mode toggle
    if (input.editModeToggle) {
        toggleEditMode();
        input.editModeToggle = false;
    }
}

void Game::handleAdvancedEditing() {
    // Handle advanced editing features
    if (input.shift && input.mouseLeft) {
        // Shift+Click for special editing actions
        switch (currentEditMode) {
            case EDIT_PLACE:
                // Place with enhanced effect
                createBrushPattern(input.mouseX / gridSize, input.mouseY / gridSize);
                break;
                
            case ERASE:
                // Erase with enhanced effect
                int gridX = input.mouseX / gridSize;
                int gridY = input.mouseY / gridSize;
                
                for (int y = -2; y <= 2; y++) {
                    for (int x = -2; x <= 2; x++) {
                        if (x * x + y * y <= 4) {
                            int targetX = gridX + x;
                            int targetY = gridY + y;
                            
                            if (targetX >= 0 && targetX < worldData[0].size() &&
                                targetY >= 0 && targetY < worldData.size()) {
                                worldData[targetY][targetX] = TILE_EMPTY;
                                worldColors[targetY][targetX] = {0, 0, 0, 0};
                            }
                        }
                    }
                }
                break;
        }
    }
}

void Game::saveWorldToFile() {
    // Save world to file (placeholder implementation)
    std::ofstream file("world_save.txt");
    if (file.is_open()) {
        // Save world dimensions
        file << worldData.size() << " " << worldData[0].size() << "\n";
        
        // Save world data
        for (size_t y = 0; y < worldData.size(); y++) {
            for (size_t x = 0; x < worldData[y].size(); x++) {
                file << worldData[y][x] << " ";
            }
            file << "\n";
        }
        
        // Save color data
        for (size_t y = 0; y < worldColors.size(); y++) {
            for (size_t x = 0; x < worldColors[y].size(); x++) {
                file << static_cast<int>(worldColors[y][x].r) << " "
                     << static_cast<int>(worldColors[y][x].g) << " "
                     << static_cast<int>(worldColors[y][x].b) << " "
                     << static_cast<int>(worldColors[y][x].a) << " ";
            }
            file << "\n";
        }
        
        file.close();
    }
}

void Game::loadWorldFromFile() {
    // Load world from file (placeholder implementation)
    std::ifstream file("world_save.txt");
    if (file.is_open()) {
        // Read world dimensions
        int width, height;
        file >> width >> height;
        
        // Resize world data
        worldData.resize(height);
        worldColors.resize(height);
        
        for (int y = 0; y < height; y++) {
            worldData[y].resize(width);
            worldColors[y].resize(width);
            
            // Read tile data
            for (int x = 0; x < width; x++) {
                file >> worldData[y][x];
            }
            
            // Read color data
            for (int x = 0; x < width; x++) {
                int r, g, b, a;
                file >> r >> g >> b >> a;
                worldColors[y][x] = {static_cast<Uint8>(r), static_cast<Uint8>(g),
                                    static_cast<Uint8>(b), static_cast<Uint8>(a)};
            }
        }
        
        file.close();
    }
}

void Game::renderProjectShowcase() {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, 5, 5, 15, 255);
    SDL_RenderClear(renderer);
    
    // Title with hologram effect
    drawHologramEffect("PROJECT SHOWCASE", 300, 80, {0, 255, 255, 255});
    
    // Subtitle
    drawGlowingText("FUTURES COUNTDOWN", 420, 140, {255, 255, 0, 255});
    
    // Project information
    drawGlowingText("Advanced Enemy AI Systems", 400, 220, {255, 255, 255, 255});
    drawText("• AIR Category: Neural Networks & Quantum AI", 350, 280, {0, 255, 255, 255});
    drawText("• SOTA Category: Cybernetics & Dimensional Entities", 350, 320, {255, 0, 255, 255});
    drawText("• Enhanced Combat Mechanics", 350, 360, {255, 255, 0, 255});
    drawText("• Adaptive Difficulty Scaling", 350, 400, {0, 255, 0, 255});
    
    // Enemy showcase section
    drawGlowingText("Enemy Categories Showcase", 400, 460, {255, 255, 255, 255});
    
    // Basic enemies
    drawText("BASIC ENEMIES:", 200, 500, {255, 100, 100, 255});
    drawText("• Basic: Standard red square enemies", 220, 520, {200, 200, 200, 255});
    drawText("• Fast: Orange triangular enemies with speed", 220, 540, {200, 200, 200, 255});
    drawText("• Heavy: Purple hexagonal armored units", 220, 560, {200, 200, 200, 255});
    drawText("• Boss: Large red circle with high health", 220, 580, {200, 200, 200, 255});
    
    // Tank enemies
    drawText("TANK-CLASS ENEMIES:", 200, 620, {255, 150, 0, 255});
    drawText("• Battle Tank: Heavy armored with turret", 220, 640, {200, 200, 200, 255});
    drawText("• Heavy Cruiser: Reinforced hexagonal design", 220, 660, {200, 200, 200, 255});
    drawText("• Fortress: Massive structure with corner turrets", 220, 680, {200, 200, 200, 255});
    drawText("• Armored Drone: Reinforced octagon with shield", 220, 700, {200, 200, 200, 255});
    drawText("• Siege Engine: Massive cannon-like structure", 220, 720, {200, 200, 200, 255});
    
    // AIR category
    drawText("AIR CATEGORY (AI Research):", 720, 500, {0, 255, 255, 255});
    drawText("• Neural Network: Complex interconnected patterns", 740, 520, {200, 200, 200, 255});
    drawText("• Predictive AI: Movement prediction algorithms", 740, 540, {200, 200, 200, 255});
    drawText("• Adaptive Learning: Morphing adaptive shapes", 740, 560, {200, 200, 200, 255});
    drawText("• Swarm Intelligence: Coordinated unit movement", 740, 580, {200, 200, 200, 255});
    drawText("• Quantum AI: Probabilistic phase shifting", 740, 600, {200, 200, 200, 255});
    
    // SOTA category
    drawText("SOTA CATEGORY (State-of-the-Art):", 720, 640, {255, 0, 255, 255});
    drawText("• Cybernetic Entity: Circuit board patterns", 740, 660, {200, 200, 200, 255});
    drawText("• Nanite Swarm: Cloud of micro machines", 740, 680, {200, 200, 200, 255});
    drawText("• Plasma Construct: Energy core with tendrils", 740, 700, {200, 200, 200, 255});
    drawText("• Gravity Manipulator: Space-warping abilities", 740, 720, {200, 200, 200, 255});
    drawText("• Dimensional Entity: Phase-shifting reality", 740, 740, {200, 200, 200, 255});
    
    // World editing showcase
    drawGlowingText("World Editing System", 400, 780, {255, 255, 255, 255});
    drawText("• Multiple brush types and editing styles", 350, 800, {200, 200, 200, 255});
    drawText("• Intuitive controls and visual feedback", 350, 820, {200, 200, 200, 255});
    drawText("• Seamless integration with gameplay", 350, 840, {200, 200, 200, 255});
    
    // Back prompt
    drawGlowingText("Press ESC or ENTER to return to menu", 350, 900, {255, 255, 255, 255});
}