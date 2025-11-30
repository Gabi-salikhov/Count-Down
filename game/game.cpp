#include "game.h"
#include <iostream>
#include <algorithm>
#include <cmath>

Game::Game()
    : window(nullptr), renderer(nullptr), font(nullptr), largeFont(nullptr),
      backgroundTexture(nullptr), starfieldTexture(nullptr),
      currentState(STATE_MENU), running(false), score(0), lives(3),
      timeRemaining(120.0f), level(1), difficultyMultiplier(1.0f),
      lastEnemySpawn(0), lastPowerupSpawn(0), lastFrameTime(0),
      lastStarfieldUpdate(0), gen(rd()) {
    
    // Initialize player
    player.x = 600;
    player.y = 500;
    player.width = 40;
    player.height = 40;
    player.color = {0, 229, 255, 255}; // Neon cyan
    player.velocityX = 0;
    player.velocityY = 0;
    player.rotation = 0;
    player.scale = 1.0f;
    player.alpha = 255;
    player.active = true;
    player.shieldActive = false;
    player.shieldTime = 0;
    player.speedMultiplier = 1.0f;
    player.weaponLevel = 1;
    player.weaponCooldown = 0;
    
    // Initialize input state
    input.left = false;
    input.right = false;
    input.up = false;
    input.down = false;
    input.space = false;
    input.escape = false;
    input.enter = false;
    input.r = false;
    input.mouseLeft = false;
    input.mouseRight = false;
    input.mouseX = 0;
    input.mouseY = 0;
}

Game::~Game() {
    cleanup();
}

bool Game::init() {
    // Create window
    window = SDL_CreateWindow("Futures Countdown", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             1200, 800, SDL_WINDOW_SHOWN);
    
    if (window == nullptr) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Create renderer
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    
    if (renderer == nullptr) {
        std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Load fonts
    font = TTF_OpenFont("assets/fonts/Orbitron-Regular.ttf", 24);
    if (font == nullptr) {
        std::cerr << "Failed to load font! SDL_ttf Error: " << TTF_GetError() << std::endl;
        font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 24);
    }
    
    largeFont = TTF_OpenFont("assets/fonts/Orbitron-Regular.ttf", 48);
    if (largeFont == nullptr) {
        std::cerr << "Failed to load large font! SDL_ttf Error: " << TTF_GetError() << std::endl;
        largeFont = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 48);
    }
    
    // Create background textures
    createBackgroundTexture();
    createStarfieldTexture();
    
    // Initialize menu
    initMenu();
    
    // Load high scores
    loadHighScores();
    
    // Initialize adaptive difficulty system
    adaptiveDifficulty.playerProfile.skillRating = 50.0f;
    adaptiveDifficulty.playerProfile.currentDifficultyMultiplier = 1.0f;
    adaptiveDifficulty.playerProfile.currentDifficultyLevel = DIFFICULTY_NORMAL;
    
    // Set running flag
    running = true;
    
    return true;
}

void Game::run() {
    lastFrameTime = SDL_GetTicks();
    
    while (running) {
        // Calculate delta time
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = static_cast<float>(currentTime - lastFrameTime) / 1000.0f;
        lastFrameTime = currentTime;
        
        // Cap delta time to prevent large jumps
        deltaTime = std::min(deltaTime, 0.1f);
        
        // Handle events
        handleEvents();
        
        // Update
        update(deltaTime);
        
        // Render
        render();
        
        // Cap frame rate
        SDL_Delay(16); // ~60 FPS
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
                }
                break;
                
            case SDL_KEYUP:
                switch (event.key.keysym.sym) {
                    case SDLK_LEFT: input.left = false; break;
                    case SDLK_RIGHT: input.right = false; break;
                    case SDLK_UP: input.up = false; break;
                    case SDLK_DOWN: input.down = false; break;
                    case SDLK_SPACE: input.space = false; break;
                    case SDLK_ESCAPE: input.escape = true; break;
                    case SDLK_RETURN: input.enter = false; break;
                    case SDLK_r: input.r = false; break;
                }
                break;
                
            case SDL_MOUSEMOTION:
                input.mouseX = event.motion.x;
                input.mouseY = event.motion.y;
                break;
                
            case SDL_MOUSEBUTTONDOWN:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    input.mouseLeft = true;
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    input.mouseRight = true;
                }
                break;
                
            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_LEFT) {
                    input.mouseLeft = false;
                } else if (event.button.button == SDL_BUTTON_RIGHT) {
                    input.mouseRight = false;
                }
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
            updateGame(deltaTime);
            break;
            
        case STATE_PAUSED:
            // Handle pause menu input
            if (input.escape) {
                pauseGame();
            }
            break;
            
        case STATE_GAME_OVER:
            // Handle game over input
            if (input.enter) {
                resetGame();
                startGame();
            }
            break;
            
        case STATE_HIGH_SCORES:
            // Handle high scores input
            if (input.escape) {
                currentState = STATE_MENU;
            }
            break;
    }
}

void Game::updateGame(float deltaTime) {
    // Update adaptive difficulty system
    adaptiveDifficulty.updatePlayerPerformance(deltaTime);
    adaptiveDifficulty.calculatePerformanceScore();
    adaptiveDifficulty.adjustDifficulty();
    
    // Update player movement
    if (input.left) player.velocityX = -300.0f * player.speedMultiplier;
    else if (input.right) player.velocityX = 300.0f * player.speedMultiplier;
    else player.velocityX = 0;
    
    if (input.up) player.velocityY = -300.0f * player.speedMultiplier;
    else if (input.down) player.velocityY = 300.0f * player.speedMultiplier;
    else player.velocityY = 0;
    
    // Update player position
    player.x += player.velocityX * deltaTime;
    player.y += player.velocityY * deltaTime;
    
    // Keep player in bounds
    player.x = std::max(0.0f, std::min(1160.0f, player.x));
    player.y = std::max(0.0f, std::min(760.0f, player.y));
    
    // Update player rotation based on movement
    if (player.velocityX != 0 || player.velocityY != 0) {
        player.rotation = atan2(player.velocityY, player.velocityX) * 180.0f / static_cast<float>(M_PI);
    }
    
    // Update player weapon cooldown
    if (player.weaponCooldown > 0) {
        player.weaponCooldown -= deltaTime;
    }
    
    // Handle player shooting
    if (input.space && player.weaponCooldown <= 0) {
        playerShoot();
    }
    
    // Handle shield activation
    if (input.r && player.shieldTime <= 0) {
        activateShield();
    }
    
    // Update shield time
    if (player.shieldActive) {
        player.shieldTime -= deltaTime;
        if (player.shieldTime <= 0) {
            player.shieldActive = false;
        }
    }
    
    // Spawn enemies
    Uint32 currentTime = SDL_GetTicks();
    float spawnRate = 2.0f / difficultyMultiplier; // Spawn faster at higher difficulty
    
    if (static_cast<float>(currentTime - lastEnemySpawn) > spawnRate * 1000.0f) {
        spawnEnemy();
        lastEnemySpawn = currentTime;
    }
    
    // Spawn powerups
    if (currentTime - lastPowerupSpawn > 10000) { // Every 10 seconds
        spawnPowerup();
        lastPowerupSpawn = currentTime;
    }
    
    // Update game objects
    updateProjectiles(deltaTime);
    updateEnemies(deltaTime);
    updatePowerups(deltaTime);
    updateParticles(deltaTime);
    updateVisualEffects(deltaTime);
    
    // Check collisions
    checkCollisions();
    
    // Update starfield
    updateStarfield();
    
    // Update time remaining
    timeRemaining -= deltaTime;
    
    // Check for game over
    if (timeRemaining <= 0 || lives <= 0) {
        gameOver();
    }
    
    // Level progression
    if (score >= level * 1000) {
        level++;
        timeRemaining += 30.0f; // Add time for new level
        difficultyMultiplier = 1.0f + static_cast<float>(level - 1) * 0.2f;
    }
}

void Game::updateMenu(float deltaTime) {
    // Handle menu input
    (void)deltaTime; // Suppress unused parameter warning
    handleMenuInput();
}

void Game::render() {
    // Clear screen
    SDL_SetRenderDrawColor(renderer, 10, 12, 15, 255); // Dark background
    SDL_RenderClear(renderer);
    
    // Draw background
    if (backgroundTexture) {
        SDL_RenderCopy(renderer, backgroundTexture, nullptr, nullptr);
    }
    
    // Draw starfield
    if (starfieldTexture) {
        SDL_RenderCopy(renderer, starfieldTexture, nullptr, nullptr);
    }
    
    // Draw based on current state
    switch (currentState) {
        case STATE_MENU:
            renderMenu();
            break;
            
        case STATE_PLAYING:
            renderGame();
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
    }
    
    // Present
    SDL_RenderPresent(renderer);
}

void Game::renderMenu() {
    // Draw title
    drawGlowingText("FUTURES COUNTDOWN", 400, 100, {0, 229, 255, 255}, largeFont);
    
    // Draw menu buttons
    for (const auto& button : menuButtons) {
        drawButton(button);
    }
    
    // Draw version info
    drawText("v1.0 - Modular Architecture", 500, 700, {100, 100, 100, 255}, font);
}

void Game::renderGame() {
    // Draw game objects
    // Draw player
    SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(player.color.r), static_cast<Uint8>(player.color.g), static_cast<Uint8>(player.color.b), static_cast<Uint8>(player.alpha));
    SDL_Rect playerRect = {static_cast<int>(player.x), static_cast<int>(player.y), 
                          static_cast<int>(player.width), static_cast<int>(player.height)};
    SDL_RenderFillRect(renderer, &playerRect);
    
    // Draw shield if active
    if (player.shieldActive) {
        SDL_SetRenderDrawColor(renderer, 0, 255, 255, 100);
        SDL_Rect shieldRect = {static_cast<int>(player.x - 10), static_cast<int>(player.y - 10),
                              static_cast<int>(player.width + 20), static_cast<int>(player.height + 20)};
        SDL_RenderDrawRect(renderer, &shieldRect);
    }
    
    // Draw enemies
    for (const auto& enemy : enemies) {
        if (enemy.active) {
            SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(enemy.color.r), static_cast<Uint8>(enemy.color.g), static_cast<Uint8>(enemy.color.b), static_cast<Uint8>(enemy.alpha));
            SDL_Rect enemyRect = {static_cast<int>(enemy.x), static_cast<int>(enemy.y),
                                 static_cast<int>(enemy.width), static_cast<int>(enemy.height)};
            SDL_RenderFillRect(renderer, &enemyRect);
        }
    }
    
    // Draw powerups
    for (const auto& powerup : powerups) {
        if (powerup.active) {
            SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(powerup.color.r), static_cast<Uint8>(powerup.color.g), static_cast<Uint8>(powerup.color.b), static_cast<Uint8>(powerup.alpha));
            SDL_Rect powerupRect = {static_cast<int>(powerup.x), static_cast<int>(powerup.y),
                                   static_cast<int>(powerup.width), static_cast<int>(powerup.height)};
            SDL_RenderFillRect(renderer, &powerupRect);
        }
    }
    
    // Draw projectiles
    for (const auto& projectile : projectiles) {
        if (projectile.active) {
            SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(projectile.color.r), static_cast<Uint8>(projectile.color.g), static_cast<Uint8>(projectile.color.b), static_cast<Uint8>(projectile.alpha));
            SDL_Rect projectileRect = {static_cast<int>(projectile.x), static_cast<int>(projectile.y),
                                      static_cast<int>(projectile.width), static_cast<int>(projectile.height)};
            SDL_RenderFillRect(renderer, &projectileRect);
        }
    }
    
    // Draw particles
    for (const auto& particle : particles) {
        if (particle.active) {
            SDL_SetRenderDrawColor(renderer, particle.color.r, particle.color.g, particle.color.b, 
                                  static_cast<Uint8>(particle.alpha));
            SDL_Rect particleRect = {static_cast<int>(particle.x), static_cast<int>(particle.y),
                                    static_cast<int>(particle.width), static_cast<int>(particle.height)};
            SDL_RenderFillRect(renderer, &particleRect);
        }
    }
    
    // Draw visual effects
    for (const auto& effect : visualEffects) {
        if (effect.lifetime > 0) {
            SDL_SetRenderDrawColor(renderer, effect.color.r, effect.color.g, effect.color.b, effect.alpha);
            // Draw circle effect
            for (int i = 0; i < 360; i += 10) {
                float angle = static_cast<float>(i) * static_cast<float>(M_PI) / 180.0f;
                int x1 = static_cast<int>(effect.x + cos(angle) * effect.radius);
                int y1 = static_cast<int>(effect.y + sin(angle) * effect.radius);
                int x2 = static_cast<int>(effect.x + cos(angle) * (effect.radius + 1));
                int y2 = static_cast<int>(effect.y + sin(angle) * (effect.radius + 1));
                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
        }
    }
    
    // Draw HUD
    drawHUD();
}

void Game::renderGameOver() {
    // Draw game over overlay
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
    SDL_Rect overlay = {0, 0, 1200, 800};
    SDL_RenderFillRect(renderer, &overlay);
    
    // Draw game over text
    drawGlowingText("GAME OVER", 450, 300, {255, 0, 0, 255}, largeFont);
    
    // Draw final score
    drawText("Final Score: " + std::to_string(score), 500, 400, {255, 255, 255, 255}, font);
    
    // Draw restart prompt
    drawText("Press ENTER to return to menu", 450, 500, {255, 255, 255, 255}, font);
}

void Game::renderPauseOverlay() {
    // Draw pause overlay
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 180);
    SDL_Rect overlay = {0, 0, 1200, 800};
    SDL_RenderFillRect(renderer, &overlay);
    
    // Draw pause text
    drawGlowingText("PAUSED", 500, 300, {255, 255, 0, 255}, largeFont);
    
    // Draw resume prompt
    drawText("Press ESC to resume", 480, 400, {255, 255, 255, 255}, font);
}

void Game::renderHighScores() {
    // Draw high scores background
    SDL_SetRenderDrawColor(renderer, 10, 12, 15, 255);
    SDL_Rect bg = {200, 100, 800, 600};
    SDL_RenderFillRect(renderer, &bg);
    
    // Draw title
    drawGlowingText("HIGH SCORES", 450, 150, {0, 229, 255, 255}, largeFont);
    
    // Draw high scores
    int y = 250;
    for (const auto& entry : highScores) {
        drawText(entry.first + ": " + std::to_string(entry.second), 400, y, {255, 255, 255, 255}, font);
        y += 40;
    }
    
    // Draw back prompt
    drawText("Press ESC to return to menu", 450, 650, {255, 255, 255, 255}, font);
}

void Game::spawnEnemy() {
    Enemy enemy;
    enemy.x = static_cast<float>(getRandomInt(50, 1150));
    enemy.y = -50;
    enemy.width = 30;
    enemy.height = 30;
    enemy.color = {255, 0, 100, 255}; // Pink
    enemy.velocityX = getRandomFloat(-100, 100);
    enemy.velocityY = getRandomFloat(50, 150);
    enemy.rotation = 0;
    enemy.scale = 1.0f;
    enemy.alpha = 255;
    enemy.active = true;
    enemy.type = ENEMY_BASIC;
    enemy.health = 20;
    enemy.shootCooldown = 0;
    enemy.canShoot = false;
    
    enemies.push_back(enemy);
}

void Game::spawnPowerup() {
    PowerUp powerup;
    powerup.x = static_cast<float>(getRandomInt(50, 1150));
    powerup.y = static_cast<float>(getRandomInt(50, 750));
    powerup.width = 20;
    powerup.height = 20;
    powerup.color = {255, 215, 0, 255}; // Gold
    powerup.velocityX = 0;
    powerup.velocityY = 0;
    powerup.rotation = 0;
    powerup.scale = 1.0f;
    powerup.alpha = 255;
    powerup.active = true;
    powerup.type = static_cast<PowerUpType>(getRandomInt(0, 4));
    powerup.pulseTime = 0;
    
    powerups.push_back(powerup);
}

void Game::createExplosion(float x, float y, int size) {
    VisualEffect effect;
    effect.x = x;
    effect.y = y;
    effect.radius = 20.0f * static_cast<float>(size);
    effect.color = {255, 100, 0, 255}; // Orange
    effect.lifetime = 0.5f;
    effect.maxLifetime = 0.5f;
    effect.type = "explosion";
    effect.alpha = 255;
    
    visualEffects.push_back(effect);
    
    // Create particles
    for (int i = 0; i < 10 * size; i++) {
        Particle particle;
        particle.x = x;
        particle.y = y;
        particle.width = particle.height = static_cast<float>(getRandomInt(2, 5));
        particle.color = {255, 150, 0, 255};
        particle.velocityX = getRandomFloat(-200, 200);
        particle.velocityY = getRandomFloat(-200, 200);
        particle.rotation = 0;
        particle.scale = 1.0f;
        particle.alpha = 255;
        particle.active = true;
        particle.lifetime = getRandomFloat(0.5f, 1.5f);
        particle.maxLifetime = particle.lifetime;
        
        particles.push_back(particle);
    }
}

void Game::createShieldEffect(float x, float y) {
    VisualEffect effect;
    effect.x = x;
    effect.y = y;
    effect.radius = 30;
    effect.color = {0, 255, 255, 255}; // Cyan
    effect.lifetime = 0.2f;
    effect.maxLifetime = 0.2f;
    effect.type = "shield";
    effect.alpha = 100;
    
    visualEffects.push_back(effect);
}

void Game::createWeaponBurst(float x, float y) {
    VisualEffect effect;
    effect.x = x;
    effect.y = y;
    effect.radius = 15;
    effect.color = {255, 255, 0, 255}; // Yellow
    effect.lifetime = 0.3f;
    effect.maxLifetime = 0.3f;
    effect.type = "weapon";
    effect.alpha = 200;
    
    visualEffects.push_back(effect);
}

void Game::checkCollisions() {
    // Check player-enemy collisions
    for (auto& enemy : enemies) {
        if (enemy.active && checkCollision(player, enemy)) {
            enemy.active = false;
            lives--;
            createExplosion(enemy.x, enemy.y, 1);
            
            if (player.shieldActive) {
                player.shieldActive = false;
                player.shieldTime = 0;
            }
        }
    }
    
    // Check player-powerup collisions
    for (auto& powerup : powerups) {
        if (powerup.active && checkCollision(player, powerup)) {
            powerup.active = false;
            applyPowerUp(powerup.type);
            createWeaponBurst(powerup.x, powerup.y);
        }
    }
    
    // Check projectile-enemy collisions
    for (auto& projectile : projectiles) {
        if (projectile.active && projectile.fromPlayer) {
            for (auto& enemy : enemies) {
                if (enemy.active && checkCollision(projectile, enemy)) {
                    projectile.active = false;
                    enemy.health -= static_cast<int>(projectile.damage);
                    
                    if (enemy.health <= 0) {
                        enemy.active = false;
                        score += 100;
                        createExplosion(enemy.x, enemy.y, 1);
                    }
                }
            }
        }
    }
}

void Game::updateProjectiles(float deltaTime) {
    for (auto& projectile : projectiles) {
        if (projectile.active) {
            projectile.x += projectile.velocityX * deltaTime;
            projectile.y += projectile.velocityY * deltaTime;
            
            // Remove projectiles that are off screen
            if (projectile.x < 0 || projectile.x > 1200 || projectile.y < 0 || projectile.y > 800) {
                projectile.active = false;
            }
        }
    }
    
    // Remove inactive projectiles
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), 
                                    [](const Projectile& p) { return !p.active; }), 
                     projectiles.end());
}

void Game::updateEnemies(float deltaTime) {
    for (auto& enemy : enemies) {
        if (enemy.active) {
            enemy.x += enemy.velocityX * deltaTime;
            enemy.y += enemy.velocityY * deltaTime;
            
            // Remove enemies that are off screen
            if (enemy.y > 850) {
                enemy.active = false;
            }
        }
    }
    
    // Remove inactive enemies
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), 
                                [](const Enemy& e) { return !e.active; }), 
                 enemies.end());
}

void Game::updatePowerups(float deltaTime) {
    for (auto& powerup : powerups) {
        if (powerup.active) {
            powerup.pulseTime += deltaTime;
            
            // Pulsing effect
            float pulse = sin(powerup.pulseTime * 5) * 0.2f + 1.0f;
            powerup.scale = pulse;
            
            // Remove powerups that are old
            if (powerup.pulseTime > 10.0f) {
                powerup.active = false;
            }
        }
    }
    
    // Remove inactive powerups
    powerups.erase(std::remove_if(powerups.begin(), powerups.end(), 
                                 [](const PowerUp& p) { return !p.active; }), 
                  powerups.end());
}

void Game::updateParticles(float deltaTime) {
    for (auto& particle : particles) {
        if (particle.active) {
            particle.x += particle.velocityX * deltaTime;
            particle.y += particle.velocityY * deltaTime;
            particle.lifetime -= deltaTime;
            
            // Fade out
            particle.alpha = static_cast<Uint8>(255 * (particle.lifetime / particle.maxLifetime));
            
            // Remove dead particles
            if (particle.lifetime <= 0) {
                particle.active = false;
            }
        }
    }
    
    // Remove inactive particles
    particles.erase(std::remove_if(particles.begin(), particles.end(), 
                                  [](const Particle& p) { return !p.active; }), 
                   particles.end());
}

void Game::updateVisualEffects(float deltaTime) {
    for (auto& effect : visualEffects) {
        effect.lifetime -= deltaTime;
        
        // Fade out
        effect.alpha = static_cast<Uint8>(255 * (effect.lifetime / effect.maxLifetime));
        
        // Shrink
        effect.radius *= 1.0f - deltaTime * 2.0f;
    }
    
    // Remove dead effects
    visualEffects.erase(std::remove_if(visualEffects.begin(), visualEffects.end(), 
                                      [](const VisualEffect& e) { return e.lifetime <= 0; }), 
                       visualEffects.end());
}

void Game::updateStarfield() {
    Uint32 currentTime = SDL_GetTicks();
    
    if (currentTime - lastStarfieldUpdate > 100) { // Update every 100ms
        lastStarfieldUpdate = currentTime;
        
        // Shift starfield down
        SDL_Rect starRect = {0, 0, 1200, 800};
        SDL_Texture* newTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, 
                                                  SDL_TEXTUREACCESS_TARGET, 1200, 800);
        
        if (newTexture) {
            SDL_SetRenderTarget(renderer, newTexture);
            SDL_RenderCopy(renderer, starfieldTexture, nullptr, &starRect);
            SDL_SetRenderTarget(renderer, nullptr);
            
            // Add new stars at the top
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            for (int i = 0; i < 5; i++) {
                int x = getRandomInt(0, 1199);
                int y = getRandomInt(0, 50);
                SDL_Rect star = {x, y, 2, 2};
                SDL_RenderFillRect(renderer, &star);
            }
            
            // Update starfield texture
            SDL_DestroyTexture(starfieldTexture);
            starfieldTexture = newTexture;
        }
    }
}

void Game::playerShoot() {
    Projectile projectile;
    projectile.x = player.x + player.width / 2;
    projectile.y = player.y;
    projectile.width = 4;
    projectile.height = 10;
    projectile.color = {0, 255, 255, 255}; // Cyan
    projectile.velocityX = 0;
    projectile.velocityY = -500;
    projectile.rotation = 0;
    projectile.scale = 1.0f;
    projectile.alpha = 255;
    projectile.active = true;
    projectile.fromPlayer = true;
    projectile.damage = 10.0f * static_cast<float>(player.weaponLevel);
    
    projectiles.push_back(projectile);
    
    // Set cooldown
    player.weaponCooldown = 0.2f / static_cast<float>(player.weaponLevel);
    
    // Create weapon burst effect
    createWeaponBurst(projectile.x, projectile.y);
}

void Game::activateShield() {
    player.shieldActive = true;
    player.shieldTime = 5.0f; // 5 seconds of shield
    createShieldEffect(player.x, player.y);
}

void Game::applyPowerUp(PowerUpType type) {
    switch (type) {
        case POWERUP_SPEED:
            player.speedMultiplier = 1.5f;
            break;
            
        case POWERUP_SHIELD:
            player.shieldActive = true;
            player.shieldTime = 10.0f;
            break;
            
        case POWERUP_MULTIPLIER:
            score += 500;
            break;
            
        case POWERUP_TIME:
            timeRemaining += 10.0f;
            break;
            
        case POWERUP_WEAPON:
            player.weaponLevel = std::min(player.weaponLevel + 1, 5);
            break;
    }
}

void Game::resetGame() {
    // Reset game state
    score = 0;
    lives = 3;
    timeRemaining = 120.0f;
    level = 1;
    difficultyMultiplier = 1.0f;
    
    // Reset player
    player.x = 600;
    player.y = 500;
    player.velocityX = 0;
    player.velocityY = 0;
    player.rotation = 0;
    player.shieldActive = false;
    player.shieldTime = 0;
    player.speedMultiplier = 1.0f;
    player.weaponLevel = 1;
    player.weaponCooldown = 0;
    
    // Clear game objects
    enemies.clear();
    powerups.clear();
    particles.clear();
    projectiles.clear();
    visualEffects.clear();
    
    // Reset timers
    lastEnemySpawn = 0;
    lastPowerupSpawn = 0;
    
    // Reset adaptive difficulty
    adaptiveDifficulty.playerProfile.skillRating = 50.0f;
    adaptiveDifficulty.playerProfile.currentDifficultyMultiplier = 1.0f;
    adaptiveDifficulty.playerProfile.currentDifficultyLevel = DIFFICULTY_NORMAL;
}

void Game::startGame() {
    currentState = STATE_PLAYING;
    resetGame();
}

void Game::pauseGame() {
    if (currentState == STATE_PLAYING) {
        currentState = STATE_PAUSED;
    } else if (currentState == STATE_PAUSED) {
        currentState = STATE_PLAYING;
    }
}

void Game::resumeGame() {
    if (currentState == STATE_PAUSED) {
        currentState = STATE_PLAYING;
    }
}

void Game::gameOver() {
    currentState = STATE_GAME_OVER;
    
    // Save high score
    saveHighScore("Player");
}

void Game::saveHighScore(const std::string& name) {
    highScores.push_back(std::make_pair(name, score));
    
    // Sort by score (descending)
    std::sort(highScores.begin(), highScores.end(), 
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    // Keep only top 10
    if (highScores.size() > 10) {
        highScores.resize(10);
    }
    
    // Save to file
    updateHighScores();
}

void Game::loadHighScores() {
    // For now, just initialize with some default scores
    highScores = {
        std::make_pair("ACE", 15000),
        std::make_pair("NOVA", 12000),
        std::make_pair("PHOENIX", 10000),
        std::make_pair("WRAITH", 8000),
        std::make_pair("TITAN", 6000),
        std::make_pair("ROGUE", 4000),
        std::make_pair("BLAZE", 2000),
        std::make_pair("STORM", 1000),
        std::make_pair("ICE", 500),
        std::make_pair("ASH", 100)
    };
}

void Game::updateHighScores() {
    // In a real implementation, this would save to a file
    // For now, we'll just keep it in memory
}

int Game::getRandomInt(int min, int max) {
    std::uniform_int_distribution<> dis(min, max);
    return dis(gen);
}

float Game::getRandomFloat(float min, float max) {
    std::uniform_real_distribution<> dis(min, max);
    return static_cast<float>(dis(gen));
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

void Game::drawText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* customFont) {
    TTF_Font* currentFont = customFont ? customFont : this->font;
    (void)currentFont; // Mark as used to avoid unused variable warning
    
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), color);
    if (surface) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
        if (texture) {
            SDL_Rect dst = {x, y, surface->w, surface->h};
            SDL_RenderCopy(renderer, texture, nullptr, &dst);
            SDL_DestroyTexture(texture);
        }
        SDL_FreeSurface(surface);
    }
}

void Game::drawGlowingText(const std::string& text, int x, int y, SDL_Color color, TTF_Font* customFont) {
    TTF_Font* currentFont = customFont ? customFont : this->font;
    
    // Draw shadow
    SDL_Color shadowColor = {0, 0, 0, 100};
    drawText(text, x + 3, y + 3, shadowColor, currentFont);
    
    // Draw main text
    drawText(text, x, y, color, currentFont);
}

void Game::drawButton(const Button& button) {
    // Draw button background
    SDL_Color bgColor = button.hovered ? button.hoverColor : button.color;
    SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    SDL_Rect bgRect = {button.x, button.y, button.width, button.height};
    SDL_RenderFillRect(renderer, &bgRect);
    
    // Draw button border
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 255);
    SDL_Rect borderRect = {button.x, button.y, button.width, button.height};
    SDL_RenderDrawRect(renderer, &borderRect);
    
    // Draw button text
    drawText(button.text, button.x + 10, button.y + 10, {255, 255, 255, 255}, font);
}

void Game::createBackgroundTexture() {
    // Create a simple grid background
    backgroundTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, 
                                        SDL_TEXTUREACCESS_TARGET, 1200, 800);
    
    if (backgroundTexture) {
        SDL_SetRenderTarget(renderer, backgroundTexture);
        SDL_SetRenderDrawColor(renderer, 10, 12, 15, 255);
        SDL_RenderClear(renderer);
        
        // Draw grid
        SDL_SetRenderDrawColor(renderer, 20, 25, 30, 255);
        for (int x = 0; x < 1200; x += 50) {
            SDL_RenderDrawLine(renderer, x, 0, x, 800);
        }
        for (int y = 0; y < 800; y += 50) {
            SDL_RenderDrawLine(renderer, 0, y, 1200, y);
        }
        
        SDL_SetRenderTarget(renderer, nullptr);
    }
}

void Game::createStarfieldTexture() {
    // Create starfield background
    starfieldTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, 
                                        SDL_TEXTUREACCESS_TARGET, 1200, 800);
    
    if (starfieldTexture) {
        SDL_SetRenderTarget(renderer, starfieldTexture);
        SDL_SetRenderDrawColor(renderer, 10, 12, 15, 255);
        SDL_RenderClear(renderer);
        
        // Draw stars
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (int i = 0; i < 200; i++) {
            int x = getRandomInt(0, 1199);
            int y = getRandomInt(0, 799);
            SDL_Rect star = {x, y, 1, 1};
            SDL_RenderFillRect(renderer, &star);
        }
        
        SDL_SetRenderTarget(renderer, nullptr);
    }
}

void Game::drawHUD() {
    // Draw score
    drawText("Score: " + std::to_string(score), 10, 10, {0, 229, 255, 255}, font);
    
    // Draw lives
    drawText("Lives: " + std::to_string(lives), 10, 40, {255, 0, 100, 255}, font);
    
    // Draw time
    drawText("Time: " + std::to_string(static_cast<int>(timeRemaining)), 10, 70, {255, 255, 0, 255}, font);
    
    // Draw level
    drawText("Level: " + std::to_string(level), 10, 100, {255, 255, 255, 255}, font);
    
    // Draw difficulty
    drawText("Difficulty: " + std::to_string(static_cast<int>(difficultyMultiplier * 100)) + "%", 
             10, 130, {255, 100, 0, 255}, font);
}

void Game::initMenu() {
    // Create menu buttons
    menuButtons = {
        {"Play", 500, 300, 200, 50, {0, 100, 200, 255}, {0, 150, 255, 255}, false, false},
        {"High Scores", 500, 370, 200, 50, {0, 100, 200, 255}, {0, 150, 255, 255}, false, false},
        {"Quit", 500, 440, 200, 50, {0, 100, 200, 255}, {0, 150, 255, 255}, false, false}
    };
}

void Game::handleMenuInput() {
    // Check for button clicks
    Button* clickedButton = getClickedButton();
    
    if (clickedButton) {
        if (clickedButton->text == "Play") {
            startGame();
        } else if (clickedButton->text == "High Scores") {
            currentState = STATE_HIGH_SCORES;
        } else if (clickedButton->text == "Quit") {
            running = false;
        }
    }
}

Game::Button* Game::getClickedButton() {
    // Check if mouse is over any button
    for (auto& button : menuButtons) {
        if (input.mouseX >= button.x && input.mouseX <= button.x + button.width &&
            input.mouseY >= button.y && input.mouseY <= button.y + button.height) {
            button.hovered = true;
            
            if (input.mouseLeft) {
                button.clicked = true;
                return &button;
            }
        } else {
            button.hovered = false;
        }
    }
    
    return nullptr;
}

void Game::cleanup() {
    // Destroy textures
    if (backgroundTexture) {
        SDL_DestroyTexture(backgroundTexture);
        backgroundTexture = nullptr;
    }
    
    if (starfieldTexture) {
        SDL_DestroyTexture(starfieldTexture);
        starfieldTexture = nullptr;
    }
    
    // Destroy fonts
    if (font) {
        TTF_CloseFont(font);
        font = nullptr;
    }
    
    if (largeFont) {
        TTF_CloseFont(largeFont);
        largeFont = nullptr;
    }
    
    // Destroy renderer and window
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}
