#include "editor.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <iostream>
#include "../core/app.h"
#include "../core/statemanager.h"

// Editor command implementations
class PlaceEntityCommand : public EditorCommand {
private:
    Editor* editor;
    EntityType type;
    float x, y;
    std::string entityId;
    
public:
    PlaceEntityCommand(Editor* editor, EntityType type, float x, float y)
        : editor(editor), type(type), x(x), y(y) {}
    
    void execute() override {
        entityId = editor->generateEntityId(type);
        editor->placeEntity(type, x, y);
    }
    
    void undo() override {
        if (!entityId.empty()) {
            editor->deleteEntity(entityId);
        }
    }
    
    std::string getDescription() const override {
        return "Place " + editor->getEntityName(type);
    }
};

class DeleteEntityCommand : public EditorCommand {
private:
    Editor* editor;
    std::string entityId;
    EntityType type;
    float x, y;
    float rotation;
    float scaleX, scaleY;
    std::map<std::string, std::string> properties;
    
public:
    DeleteEntityCommand(Editor* editor, const std::string& entityId)
        : editor(editor), entityId(entityId) {
        // Store entity data for undo
        // This would require getting the entity data from the level
        // For now, we'll just store basic info
    }
    
    void execute() override {
        editor->deleteEntity(entityId);
    }
    
    void undo() override {
        // Restore entity with stored data
        editor->placeEntity(type, x, y);
        // Restore properties
    }
    
    std::string getDescription() const override {
        return "Delete Entity";
    }
};

class MoveEntityCommand : public EditorCommand {
private:
    Editor* editor;
    std::string entityId;
    float oldX, oldY;
    float newX, newY;
    
public:
    MoveEntityCommand(Editor* editor, const std::string& entityId, float oldX, float oldY, float newX, float newY)
        : editor(editor), entityId(entityId), oldX(oldX), oldY(oldY), newX(newX), newY(newY) {}
    
    void execute() override {
        editor->moveEntity(entityId, newX, newY);
    }
    
    void undo() override {
        editor->moveEntity(entityId, oldX, oldY);
    }
    
    std::string getDescription() const override {
        return "Move Entity";
    }
};

// Editor implementation
Editor::Editor(std::shared_ptr<UIManager> uiManager, 
               std::shared_ptr<InputManager> inputManager, 
               std::shared_ptr<WindowManager> windowManager)
    : uiManager(uiManager), inputManager(inputManager), windowManager(windowManager),
      mode(EDIT_MODE_PLACE),
      grid({true, 32.0f, true, 0.3f, {0, 229, 255, 100}}),
      camera({0.0f, 0.0f, 1.0f, 1.0f, 5.0f}),
      selection({}, false, false, 0, 0, 0, 0),
      currentLevel(nullptr),
      currentLevelPath(""),
      undoStack(),
      redoStack(),
      maxUndoSteps(50),
      showGrid(true),
      showHelpers(true),
      snapToGrid(true),
      gridSize(32.0f),
      mouseDown(false),
      mouseX(0),
      mouseY(0),
      worldMouseX(0),
      worldMouseY(0),
      selectedEntityType(ENTITY_PLAYER),
      placingEntity(false),
      entityPreviewX(0),
      entityPreviewY(0),
      playtesting(false) {
}

Editor::~Editor() {
    cleanup();
}

bool Editor::init() {
    // Create UI panels
    createMainPanel();
    createToolbarPanel();
    createPropertiesPanel();
    createEntityPalettePanel();
    createTimelinePanel();
    
    return true;
}

void Editor::cleanup() {
    // Clean up UI components
    mainPanel.reset();
    toolbarPanel.reset();
    propertiesPanel.reset();
    entityPalettePanel.reset();
    timelinePanel.reset();
    
    // Clear mode buttons
    modeButtons.clear();
    
    // Clear entity buttons
    entityButtons.clear();
    
    // Clear property elements
    propertyElements.clear();
    
    // Clear undo/redo stacks
    std::stack<std::unique_ptr<EditorCommand>>().swap(undoStack);
    std::stack<std::unique_ptr<EditorCommand>>().swap(redoStack);
    
    // Clean up playtest state
    if (playtesting) {
        cleanupPlaytest();
    }
}

void Editor::update(float deltaTime) {
    // Update camera
    camera.update(deltaTime);
    
    // Update mouse position
    updateMousePosition();
    
    // Update entity preview if placing
    if (placingEntity) {
        updateEntityPreview();
    }
    
    // Update UI
    if (uiManager) {
        uiManager->update(deltaTime);
    }
    
    // Update playtest if active
    if (playtesting && playtestState) {
        // Update playtest state
        // This would be handled by the game state manager
    }
}

void Editor::render(SDL_Renderer* renderer) {
    if (!renderer) return;
    
    // Clear screen with dark background
    SDL_SetRenderDrawColor(renderer, 10, 12, 15, 255);
    SDL_RenderClear(renderer);
    
    // Render grid if enabled
    if (showGrid) {
        renderGrid(renderer);
    }
    
    // Render level entities
    if (currentLevel) {
        // This would render all entities in the current level
        // For now, we'll just render a placeholder
    }
    
    // Render entity preview if placing
    if (placingEntity) {
        renderEntityPreview(renderer);
    }
    
    // Render selection box if dragging
    if (selection.dragSelect) {
        renderSelectionBox(renderer);
    }
    
    // Render helpers if enabled
    if (showHelpers) {
        renderHelpers(renderer);
    }
    
    // Render UI
    if (uiManager) {
        uiManager->render();
    }
}

bool Editor::handleEvent(const SDL_Event& event) {
    // Handle UI events first
    if (uiManager && uiManager->handleEvent(event)) {
        return true;
    }
    
    // Handle editor-specific events
    switch (event.type) {
        case SDL_KEYDOWN: {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE:
                    if (placingEntity) {
                        cancelEntityPlacement();
                    } else if (playtesting) {
                        stopPlaytest();
                    }
                    break;
                    
                case SDLK_s:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        saveLevel(currentLevelPath);
                    }
                    break;
                    
                case SDLK_n:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        newLevel();
                    }
                    break;
                    
                case SDLK_o:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        // Open level dialog
                    }
                    break;
                    
                case SDLK_z:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        undo();
                    }
                    break;
                    
                case SDLK_y:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        redo();
                    }
                    break;
                    
                case SDLK_DELETE:
                    // Delete selected entities
                    for (const auto& entityId : selection.entityIds) {
                        deleteEntity(entityId);
                    }
                    break;
                    
                case SDLK_g:
                    if (event.key.keysym.mod & KMOD_CTRL) {
                        setGridEnabled(!showGrid);
                    }
                    break;
                    
                case SDLK_SPACE:
                    if (!playtesting) {
                        startPlaytest();
                    } else {
                        stopPlaytest();
                    }
                    break;
            }
            break;
        }
        
        case SDL_MOUSEBUTTONDOWN: {
            if (event.button.button == SDL_BUTTON_LEFT) {
                mouseDown = true;
                
                if (mode == EDIT_MODE_PLACE) {
                    startEntityPlacement(selectedEntityType);
                } else if (mode == EDIT_MODE_SELECT) {
                    selection.dragStartX = mouseX;
                    selection.dragStartY = mouseY;
                    selection.dragEndX = mouseX;
                    selection.dragEndY = mouseY;
                    selection.dragSelect = true;
                    
                    // Check if clicking on an entity
                    // If not, clear selection
                    bool clickedOnEntity = false; // This would be determined by raycasting
                    if (!clickedOnEntity) {
                        clearSelection();
                    }
                }
            } else if (event.button.button == SDL_BUTTON_RIGHT) {
                // Context menu
            } else if (event.button.button == SDL_BUTTON_MIDDLE) {
                // Start camera panning
            }
            break;
        }
        
        case SDL_MOUSEBUTTONUP: {
            if (event.button.button == SDL_BUTTON_LEFT) {
                mouseDown = false;
                
                if (placingEntity) {
                    confirmEntityPlacement();
                } else if (selection.dragSelect) {
                    selection.dragSelect = false;
                    updateSelectionFromDrag();
                }
            } else if (event.button.button == SDL_BUTTON_MIDDLE) {
                // Stop camera panning
            }
            break;
        }
        
        case SDL_MOUSEMOTION: {
            if (mouseDown) {
                if (mode == EDIT_MODE_SELECT && selection.dragSelect) {
                    selection.dragEndX = mouseX;
                    selection.dragEndY = mouseY;
                } else if (event.button.state & SDL_BUTTON_MIDDLE) {
                    // Pan camera
                    panCamera(event.motion.xrel, event.motion.yrel);
                }
            }
            break;
        }
        
        case SDL_MOUSEWHEEL: {
            // Zoom camera
            zoomCamera(event.wheel.y > 0 ? 1.1f : 0.9f);
            break;
        }
    }
    
    return false;
}

bool Editor::newLevel() {
    // Create a new level
    currentLevel = std::make_shared<Level>();
    currentLevelPath = "";
    
    // Clear selection
    clearSelection();
    
    // Clear undo/redo history
    clearUndoHistory();
    
    return true;
}

bool Editor::openLevel(const std::string& path) {
    // Load level from file
    // This would use the Level class to load from JSON
    currentLevel = std::make_shared<Level>();
    currentLevelPath = path;
    
    // Clear selection
    clearSelection();
    
    // Clear undo/redo history
    clearUndoHistory();
    
    return true;
}

bool Editor::saveLevel(const std::string& path) {
    if (!currentLevel) return false;
    
    // Save level to file
    // This would use the Level class to save to JSON
    currentLevelPath = path;
    
    return true;
}

bool Editor::saveLevelAs(const std::string& path) {
    return saveLevel(path);
}

bool Editor::closeLevel() {
    if (currentLevel && !currentLevelPath.empty()) {
        // Ask to save if changes were made
    }
    
    currentLevel = nullptr;
    currentLevelPath = "";
    
    // Clear selection
    clearSelection();
    
    // Clear undo/redo history
    clearUndoHistory();
    
    return true;
}

void Editor::setMode(EditorMode mode) {
    this->mode = mode;
    
    // Update UI to reflect current mode
    for (auto& pair : modeButtons) {
        if (pair.first == mode) {
            pair.second->setGlowEffect(true);
        } else {
            pair.second->setGlowEffect(false);
        }
    }
}

void Editor::placeEntity(EntityType type, float x, float y) {
    // This would create a new entity in the current level
    // For now, we'll just log the action
    std::cout << "Placing entity of type " << type << " at (" << x << ", " << y << ")" << std::endl;
}

void Editor::deleteEntity(const std::string& entityId) {
    // This would remove the entity from the current level
    // For now, we'll just log the action
    std::cout << "Deleting entity with ID: " << entityId << std::endl;
}

void Editor::moveEntity(const std::string& entityId, float newX, float newY) {
    // This would move the entity to the new position
    // For now, we'll just log the action
    std::cout << "Moving entity " << entityId << " to (" << newX << ", " << newY << ")" << std::endl;
}

void Editor::rotateEntity(const std::string& entityId, float angle) {
    // This would rotate the entity
    // For now, we'll just log the action
    std::cout << "Rotating entity " << entityId << " by " << angle << " radians" << std::endl;
}

void Editor::scaleEntity(const std::string& entityId, float scaleX, float scaleY) {
    // This would scale the entity
    // For now, we'll just log the action
    std::cout << "Scaling entity " << entityId << " to (" << scaleX << ", " << scaleY << ")" << std::endl;
}

void Editor::clearSelection() {
    selection.entityIds.clear();
    selection.multiSelect = false;
    updatePropertyUI();
}

void Editor::selectEntity(const std::string& entityId) {
    if (!selection.contains(entityId)) {
        selection.add(entityId);
        updatePropertyUI();
    }
}

void Editor::deselectEntity(const std::string& entityId) {
    if (selection.contains(entityId)) {
        selection.remove(entityId);
        updatePropertyUI();
    }
}

void Editor::toggleEntitySelection(const std::string& entityId) {
    if (selection.contains(entityId)) {
        selection.remove(entityId);
    } else {
        selection.add(entityId);
    }
    updatePropertyUI();
}

void Editor::selectAll() {
    // This would select all entities in the current level
    // For now, we'll just log the action
    std::cout << "Selecting all entities" << std::endl;
}

void Editor::invertSelection() {
    // This would invert the current selection
    // For now, we'll just log the action
    std::cout << "Inverting selection" << std::endl;
}

void Editor::resetCamera() {
    camera.x = 0.0f;
    camera.y = 0.0f;
    camera.zoom = 1.0f;
    camera.targetZoom = 1.0f;
}

void Editor::setCameraPosition(float x, float y) {
    camera.x = x;
    camera.y = y;
}

void Editor::zoomCamera(float zoom) {
    camera.targetZoom = std::max(0.1f, std::min(zoom, 5.0f));
}

void Editor::panCamera(float dx, float dy) {
    camera.x -= dx / camera.zoom;
    camera.y -= dy / camera.zoom;
}

void Editor::setGridEnabled(bool enabled) {
    showGrid = enabled;
    grid.enabled = enabled;
}

void Editor::setGridSize(float size) {
    gridSize = size;
    grid.size = size;
}

void Editor::setGridSnap(bool snap) {
    snapToGrid = snap;
    grid.snap = snap;
}

void Editor::setGridOpacity(float opacity) {
    grid.opacity = opacity;
}

void Editor::setGridColor(const SDL_Color& color) {
    grid.color = color;
}

void Editor::undo() {
    if (canUndo()) {
        auto command = std::move(undoStack.top());
        undoStack.pop();
        
        command->undo();
        redoStack.push(std::move(command));
        
        // Limit redo stack size
        if (redoStack.size() > maxUndoSteps) {
            redoStack.pop();
        }
    }
}

void Editor::redo() {
    if (canRedo()) {
        auto command = std::move(redoStack.top());
        redoStack.pop();
        
        command->execute();
        undoStack.push(std::move(command));
        
        // Limit undo stack size
        if (undoStack.size() > maxUndoSteps) {
            undoStack.pop();
        }
    }
}

void Editor::clearUndoHistory() {
    std::stack<std::unique_ptr<EditorCommand>>().swap(undoStack);
    std::stack<std::unique_ptr<EditorCommand>>().swap(redoStack);
}

void Editor::startPlaytest() {
    if (!currentLevel) return;
    
    playtesting = true;
    
    // Initialize playtest state
    initializePlaytest();
}

void Editor::stopPlaytest() {
    if (!playtesting) return;
    
    playtesting = false;
    
    // Clean up playtest state
    cleanupPlaytest();
}

void Editor::setShowGrid(bool show) {
    showGrid = show;
}

void Editor::setShowHelpers(bool show) {
    showHelpers = show;
}

void Editor::setSnapToGrid(bool snap) {
    snapToGrid = snap;
    grid.snap = snap;
}

void Editor::setGridSize(float size) {
    gridSize = size;
    grid.size = size;
}

void Editor::worldToScreen(float worldX, float worldY, float& screenX, float& screenY) const {
    screenX = (worldX - camera.x) * camera.zoom + windowManager->getWidth() / 2.0f;
    screenY = (worldY - camera.y) * camera.zoom + windowManager->getHeight() / 2.0f;
}

void Editor::screenToWorld(float screenX, float screenY, float& worldX, float& worldY) const {
    worldX = (screenX - windowManager->getWidth() / 2.0f) / camera.zoom + camera.x;
    worldY = (screenY - windowManager->getHeight() / 2.0f) / camera.zoom + camera.y;
}

bool Editor::screenToWorldRect(float screenX, float screenY, float screenW, float screenH, 
                              float& worldX, float& worldY, float& worldW, float& worldH) const {
    float x1, y1, x2, y2;
    screenToWorld(screenX, screenY, x1, y1);
    screenToWorld(screenX + screenW, screenY + screenH, x2, y2);
    
    worldX = std::min(x1, x2);
    worldY = std::min(y1, y2);
    worldW = std::abs(x2 - x1);
    worldH = std::abs(y2 - y1);
    
    return true;
}

std::string Editor::generateEntityId(EntityType type) {
    static std::map<EntityType, int> entityCounters;
    entityCounters[type]++;
    
    std::string typeName;
    switch (type) {
        case ENTITY_PLAYER: typeName = "player"; break;
        case ENEMY_BASIC: typeName = "enemy_basic"; break;
        case ENEMY_FAST: typeName = "enemy_fast"; break;
        case ENEMY_HEAVY: typeName = "enemy_heavy"; break;
        case ENEMY_SNIPER: typeName = "enemy_sniper"; break;
        case ENEMY_WAVE: typeName = "enemy_wave"; break;
        case POWERUP_SPEED: typeName = "powerup_speed"; break;
        case POWERUP_HEALTH: typeName = "powerup_health"; break;
        case POWERUP_WEAPON: typeName = "powerup_weapon"; break;
        case POWERUP_SHIELD: typeName = "powerup_shield"; break;
        case HAZARD_OBSTACLE: typeName = "hazard_obstacle"; break;
        case HAZARD_LASER: typeName = "hazard_laser"; break;
        case SPAWN_POINT: typeName = "spawn_point"; break;
        case CHECKPOINT: typeName = "checkpoint"; break;
        default: typeName = "entity"; break;
    }
    
    return typeName + "_" + std::to_string(entityCounters[type]);
}

std::string Editor::getEntityName(EntityType type) const {
    switch (type) {
        case ENTITY_PLAYER: return "Player";
        case ENEMY_BASIC: return "Basic Enemy";
        case ENEMY_FAST: return "Fast Enemy";
        case ENEMY_HEAVY: return "Heavy Enemy";
        case ENEMY_SNIPER: return "Sniper Enemy";
        case ENEMY_WAVE: return "Wave Enemy";
        case POWERUP_SPEED: return "Speed Powerup";
        case POWERUP_HEALTH: return "Health Powerup";
        case POWERUP_WEAPON: return "Weapon Powerup";
        case POWERUP_SHIELD: return "Shield Powerup";
        case HAZARD_OBSTACLE: return "Obstacle";
        case HAZARD_LASER: return "Laser";
        case SPAWN_POINT: return "Spawn Point";
        case CHECKPOINT: return "Checkpoint";
        default: return "Unknown";
    }
}

SDL_Color Editor::getEntityColor(EntityType type) const {
    switch (type) {
        case ENTITY_PLAYER: return {0, 255, 0, 255};      // Green
        case ENEMY_BASIC: return {255, 0, 0, 255};        // Red
        case ENEMY_FAST: return {255, 165, 0, 255};      // Orange
        case ENEMY_HEAVY: return {139, 0, 0, 255};       // Dark Red
        case ENEMY_SNIPER: return {128, 0, 128, 255};    // Purple
        case ENEMY_WAVE: return {0, 0, 255, 255};        // Blue
        case POWERUP_SPEED: return {255, 255, 0, 255};   // Yellow
        case POWERUP_HEALTH: return {255, 192, 203, 255};// Pink
        case POWERUP_WEAPON: return {255, 215, 0, 255};  // Gold
        case POWERUP_SHIELD: return {0, 191, 255, 255};  // Deep Sky Blue
        case HAZARD_OBSTACLE: return {105, 105, 105, 255};// Dim Gray
        case HAZARD_LASER: return {255, 0, 255, 255};    // Magenta
        case SPAWN_POINT: return {0, 229, 255, 255};     // Neon Cyan
        case CHECKPOINT: return {255, 140, 0, 255};      // Dark Orange
        default: return {255, 255, 255, 255};            // White
    }
}

void Editor::createMainPanel() {
    // Create main editor panel
    mainPanel = std::make_unique<Panel>("main_panel", "Main Panel", 
                                        0, 0, windowManager->getWidth(), windowManager->getHeight(), 
                                        inputManager.get());
    mainPanel->setBackgroundColor({10, 12, 15, 255});
    mainPanel->setBorderColor({0, 229, 255, 0});
    mainPanel->setBorderWidth(0);
    mainPanel->setCornerRadius(0);
    mainPanel->setGridEnabled(false);
    
    uiManager->addRootElement(std::move(mainPanel));
}

void Editor::createToolbarPanel() {
    // Create toolbar panel
    toolbarPanel = std::make_unique<Panel>("toolbar_panel", "Toolbar Panel", 
                                           0, 0, windowManager->getWidth(), 40, 
                                           inputManager.get());
    toolbarPanel->setBackgroundColor({10, 12, 15, 200});
    toolbarPanel->setBorderColor({0, 229, 255, 100});
    toolbarPanel->setBorderWidth(1);
    toolbarPanel->setCornerRadius(0);
    toolbarPanel->setGridEnabled(false);
    
    // Create mode buttons
    float buttonX = 10;
    float buttonY = 5;
    float buttonWidth = 30;
    float buttonHeight = 30;
    
    // Place button
    modeButtons[EDIT_MODE_PLACE] = std::make_unique<Button>("place_btn", "Place", "P", 
                                                            buttonX, buttonY, buttonWidth, buttonHeight, 
                                                            inputManager.get());
    modeButtons[EDIT_MODE_PLACE]->setOnClick([this]() { setMode(EDIT_MODE_PLACE); });
    modeButtons[EDIT_MODE_PLACE]->setGlowEffect(true);
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_PLACE]));
    
    buttonX += buttonWidth + 5;
    
    // Select button
    modeButtons[EDIT_MODE_SELECT] = std::make_unique<Button>("select_btn", "Select", "S", 
                                                             buttonX, buttonY, buttonWidth, buttonHeight, 
                                                             inputManager.get());
    modeButtons[EDIT_MODE_SELECT]->setOnClick([this]() { setMode(EDIT_MODE_SELECT); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_SELECT]));
    
    buttonX += buttonWidth + 5;
    
    // Move button
    modeButtons[EDIT_MODE_MOVE] = std::make_unique<Button>("move_btn", "Move", "M", 
                                                           buttonX, buttonY, buttonWidth, buttonHeight, 
                                                           inputManager.get());
    modeButtons[EDIT_MODE_MOVE]->setOnClick([this]() { setMode(EDIT_MODE_MOVE); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_MOVE]));
    
    buttonX += buttonWidth + 5;
    
    // Rotate button
    modeButtons[EDIT_MODE_ROTATE] = std::make_unique<Button>("rotate_btn", "Rotate", "R", 
                                                             buttonX, buttonY, buttonWidth, buttonHeight, 
                                                             inputManager.get());
    modeButtons[EDIT_MODE_ROTATE]->setOnClick([this]() { setMode(EDIT_MODE_ROTATE); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_ROTATE]));
    
    buttonX += buttonWidth + 5;
    
    // Scale button
    modeButtons[EDIT_MODE_SCALE] = std::make_unique<Button>("scale_btn", "Scale", "T", 
                                                             buttonX, buttonY, buttonWidth, buttonHeight, 
                                                             inputManager.get());
    modeButtons[EDIT_MODE_SCALE]->setOnClick([this]() { setMode(EDIT_MODE_SCALE); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_SCALE]));
    
    buttonX += buttonWidth + 5;
    
    // Delete button
    modeButtons[EDIT_MODE_DELETE] = std::make_unique<Button>("delete_btn", "Delete", "Del", 
                                                             buttonX, buttonY, buttonWidth, buttonHeight, 
                                                             inputManager.get());
    modeButtons[EDIT_MODE_DELETE]->setOnClick([this]() { setMode(EDIT_MODE_DELETE); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_DELETE]));
    
    buttonX += buttonWidth + 5;
    
    // Properties button
    modeButtons[EDIT_MODE_PROPERTIES] = std::make_unique<Button>("properties_btn", "Properties", "Prop", 
                                                                  buttonX, buttonY, buttonWidth, buttonHeight, 
                                                                  inputManager.get());
    modeButtons[EDIT_MODE_PROPERTIES]->setOnClick([this]() { setMode(EDIT_MODE_PROPERTIES); });
    toolbarPanel->addChild(std::move(modeButtons[EDIT_MODE_PROPERTIES]));
    
    // Add toolbar to main panel
    mainPanel->addChild(std::move(toolbarPanel));
}

void Editor::createPropertiesPanel() {
    // Create properties panel
    propertiesPanel = std::make_unique<Panel>("properties_panel", "Properties Panel", 
                                              windowManager->getWidth() - 250, 50, 240, windowManager->getHeight() - 100, 
                                              inputManager.get());
    propertiesPanel->setBackgroundColor({10, 12, 15, 200});
    propertiesPanel->setBorderColor({0, 229, 255, 100});
    propertiesPanel->setBorderWidth(1);
    propertiesPanel->setCornerRadius(4);
    propertiesPanel->setGridEnabled(true);
    propertiesPanel->setGridColor({0, 229, 255, 20});
    propertiesPanel->setGridSize(20);
    
    // Add properties panel to main panel
    mainPanel->addChild(std::move(propertiesPanel));
}

void Editor::createEntityPalettePanel() {
    // Create entity palette panel
    entityPalettePanel = std::make_unique<Panel>("entity_palette_panel", "Entity Palette", 
                                                  10, 50, 200, windowManager->getHeight() - 100, 
                                                  inputManager.get());
    entityPalettePanel->setBackgroundColor({10, 12, 15, 200});
    entityPalettePanel->setBorderColor({0, 229, 255, 100});
    entityPalettePanel->setBorderWidth(1);
    entityPalettePanel->setCornerRadius(4);
    entityPalettePanel->setGridEnabled(true);
    entityPalettePanel->setGridColor({0, 229, 255, 20});
    entityPalettePanel->setGridSize(20);
    
    // Create entity buttons
    float buttonX = 20;
    float buttonY = 20;
    float buttonWidth = 160;
    float buttonHeight = 30;
    float buttonSpacing = 5;
    
    for (int i = 0; i < ENTITY_COUNT; i++) {
        EntityType type = static_cast<EntityType>(i);
        
        entityButtons[type] = std::make_unique<Button>("entity_btn_" + std::to_string(i), 
                                                       getEntityName(type), 
                                                       getEntityName(type), 
                                                       buttonX, buttonY, buttonWidth, buttonHeight, 
                                                       inputManager.get());
        entityButtons[type]->setNormalColor(getEntityColor(type));
        entityButtons[type]->setHoverColor({255, 255, 255, 255});
        entityButtons[type]->setPressedColor({getEntityColor(type).r, getEntityColor(type).g, getEntityColor(type).b, 200});
        entityButtons[type]->setOnClick([this, type]() { 
            selectedEntityType = type; 
            if (mode == EDIT_MODE_PLACE) {
                startEntityPlacement(type);
            }
        });
        
        entityPalettePanel->addChild(std::move(entityButtons[type]));
        
        buttonY += buttonHeight + buttonSpacing;
    }
    
    // Add entity palette to main panel
    mainPanel->addChild(std::move(entityPalettePanel));
}

void Editor::createTimelinePanel() {
    // Create timeline panel
    timelinePanel = std::make_unique<Panel>("timeline_panel", "Timeline Panel", 
                                            10, windowManager->getHeight() - 90, windowManager->getWidth() - 20, 80, 
                                            inputManager.get());
    timelinePanel->setBackgroundColor({10, 12, 15, 200});
    timelinePanel->setBorderColor({0, 229, 255, 100});
    timelinePanel->setBorderWidth(1);
    timelinePanel->setCornerRadius(4);
    timelinePanel->setGridEnabled(true);
    timelinePanel->setGridColor({0, 229, 255, 20});
    timelinePanel->setGridSize(20);
    
    // Add timeline panel to main panel
    mainPanel->addChild(std::move(timelinePanel));
}

void Editor::executeCommand(std::unique_ptr<EditorCommand> command) {
    if (command) {
        command->execute();
        undoStack.push(std::move(command));
        
        // Limit undo stack size
        if (undoStack.size() > maxUndoSteps) {
            undoStack.pop();
        }
        
        // Clear redo stack when new command is executed
        std::stack<std::unique_ptr<EditorCommand>>().swap(redoStack);
    }
}

void Editor::updateMousePosition() {
    int mouseX, mouseY;
    SDL_GetMouseState(&mouseX, &mouseY);
    
    this->mouseX = static_cast<float>(mouseX);
    this->mouseY = static_cast<float>(mouseY);
    
    // Convert to world coordinates
    screenToWorld(this->mouseX, this->mouseY, worldMouseX, worldMouseY);
}

void Editor::updateEntityPreview() {
    if (!placingEntity) return;
    
    // Update entity preview position
    entityPreviewX = worldMouseX;
    entityPreviewY = worldMouseY;
    
    // Snap to grid if enabled
    if (snapToGrid) {
        entityPreviewX = round(entityPreviewX / gridSize) * gridSize;
        entityPreviewY = round(entityPreviewY / gridSize) * gridSize;
    }
}

void Editor::renderEntityPreview(SDL_Renderer* renderer) {
    if (!placingEntity) return;
    
    // Convert world position to screen position
    float screenX, screenY;
    worldToScreen(entityPreviewX, entityPreviewY, screenX, screenY);
    
    // Get entity color
    SDL_Color color = getEntityColor(selectedEntityType);
    
    // Render entity preview
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 128); // Semi-transparent
    SDL_Rect previewRect = {
        static_cast<int>(screenX - 16),
        static_cast<int>(screenY - 16),
        32, 32
    };
    SDL_RenderFillRect(renderer, &previewRect);
    
    // Render entity outline
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
    SDL_RenderDrawRect(renderer, &previewRect);
}

void Editor::renderSelectionBox(SDL_Renderer* renderer) {
    if (!selection.dragSelect) return;
    
    // Calculate selection box in screen coordinates
    float x = std::min(selection.dragStartX, selection.dragEndX);
    float y = std::min(selection.dragStartY, selection.dragEndY);
    float w = std::abs(selection.dragEndX - selection.dragStartX);
    float h = std::abs(selection.dragEndY - selection.dragStartY);
    
    // Render selection box
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 100);
    SDL_Rect selectionRect = {
        static_cast<int>(x),
        static_cast<int>(y),
        static_cast<int>(w),
        static_cast<int>(h)
    };
    SDL_RenderDrawRect(renderer, &selectionRect);
    
    // Render dashed lines
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 50);
    for (int i = 0; i < w; i += 10) {
        SDL_RenderDrawLine(renderer, static_cast<int>(x + i), static_cast<int>(y), 
                          static_cast<int>(x + i + 5), static_cast<int>(y));
        SDL_RenderDrawLine(renderer, static_cast<int>(x + i), static_cast<int>(y + h), 
                          static_cast<int>(x + i + 5), static_cast<int>(y + h));
    }
    
    for (int i = 0; i < h; i += 10) {
        SDL_RenderDrawLine(renderer, static_cast<int>(x), static_cast<int>(y + i), 
                          static_cast<int>(x), static_cast<int>(y + i + 5));
        SDL_RenderDrawLine(renderer, static_cast<int>(x + w), static_cast<int>(y + i), 
                          static_cast<int>(x + w), static_cast<int>(y + i + 5));
    }
}

void Editor::renderGrid(SDL_Renderer* renderer) {
    if (!showGrid) return;
    
    // Calculate visible grid range
    float worldLeft, worldTop, worldRight, worldBottom;
    screenToWorld(0, 0, worldLeft, worldTop);
    screenToWorld(windowManager->getWidth(), windowManager->getHeight(), worldRight, worldBottom);
    
    // Extend range to include grid cells
    worldLeft = floor(worldLeft / grid.size) * grid.size;
    worldTop = floor(worldTop / grid.size) * grid.size;
    worldRight = ceil(worldRight / grid.size) * grid.size;
    worldBottom = ceil(worldBottom / grid.size) * grid.size;
    
    // Convert grid positions to screen coordinates
    float screenLeft, screenTop, screenRight, screenBottom;
    worldToScreen(worldLeft, worldTop, screenLeft, screenTop);
    worldToScreen(worldRight, worldBottom, screenRight, screenBottom);
    
    // Calculate grid cell size in screen coordinates
    float cellSize = grid.size * camera.zoom;
    
    // Render grid lines
    SDL_SetRenderDrawColor(renderer, grid.color.r, grid.color.g, grid.color.b, 
                          static_cast<Uint8>(grid.color.a * grid.opacity));
    
    // Vertical lines
    for (float x = worldLeft; x <= worldRight; x += grid.size) {
        float screenX, screenY;
        worldToScreen(x, 0, screenX, screenY);
        
        // Only render if visible
        if (screenX >= -cellSize && screenX <= windowManager->getWidth() + cellSize) {
            SDL_RenderDrawLine(renderer, static_cast<int>(screenX), static_cast<int>(screenTop),
                              static_cast<int>(screenX), static_cast<int>(screenBottom));
        }
    }
    
    // Horizontal lines
    for (float y = worldTop; y <= worldBottom; y += grid.size) {
        float screenX, screenY;
        worldToScreen(0, y, screenX, screenY);
        
        // Only render if visible
        if (screenY >= -cellSize && screenY <= windowManager->getHeight() + cellSize) {
            SDL_RenderDrawLine(renderer, static_cast<int>(screenLeft), static_cast<int>(screenY),
                              static_cast<int>(screenRight), static_cast<int>(screenY));
        }
    }
    
    // Render origin lines
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 100);
    float originX, originY;
    worldToScreen(0, 0, originX, originY);
    
    // Vertical origin line
    if (originX >= -cellSize && originX <= windowManager->getWidth() + cellSize) {
        SDL_RenderDrawLine(renderer, static_cast<int>(originX), static_cast<int>(screenTop), 
                          static_cast<int>(originX), static_cast<int>(screenBottom));
    }
    
    // Horizontal origin line
    if (originY >= -cellSize && originY <= windowManager->getHeight() + cellSize) {
        SDL_RenderDrawLine(renderer, static_cast<int>(screenLeft), static_cast<int>(originY), 
                          static_cast<int>(screenRight), static_cast<int>(originY));
    }
}

void Editor::renderHelpers(SDL_Renderer* renderer) {
    if (!showHelpers) return;
    
    // Render camera info
    std::stringstream cameraInfo;
    cameraInfo << "Camera: (" << camera.x << ", " << camera.y << ") Zoom: " << camera.zoom;
    
    // This would render the camera info text
    // For now, we'll just log it
    std::cout << cameraInfo.str() << std::endl;
    
    // Render mouse position
    std::stringstream mouseInfo;
    mouseInfo << "Mouse: (" << worldMouseX << ", " << worldMouseY << ")";
    
    // This would render the mouse position text
    // For now, we'll just log it
    std::cout << mouseInfo.str() << std::endl;
}

void Editor::startEntityPlacement(EntityType type) {
    selectedEntityType = type;
    placingEntity = true;
    entityPreviewX = worldMouseX;
    entityPreviewY = worldMouseY;
}

void Editor::cancelEntityPlacement() {
    placingEntity = false;
}

void Editor::confirmEntityPlacement() {
    if (!placingEntity) return;
    
    // Create placement command
    auto command = std::make_unique<PlaceEntityCommand>(this, selectedEntityType, entityPreviewX, entityPreviewY);
    
    // Execute command
    executeCommand(std::move(command));
    
    // Reset placement state
    placingEntity = false;
}

void Editor::updateSelectionFromDrag() {
    if (!selection.dragSelect) return;
    
    // Calculate selection box in world coordinates
    float worldX, worldY, worldW, worldH;
    screenToWorldRect(selection.dragStartX, selection.dragStartY, 
                      selection.dragEndX - selection.dragStartX, 
                      selection.dragEndY - selection.dragStartY, 
                      worldX, worldY, worldW, worldH);
    
    // Find entities within selection box
    // This would require iterating through all entities in the level
    // For now, we'll just log the action
    std::cout << "Selecting entities in box: (" << worldX << ", " << worldY << ") " 
              << worldW << "x" << worldH << std::endl;
}

bool Editor::isPointInSelection(float x, float y) const {
    // Check if point is within any selected entity
    // This would require checking each selected entity
    // For now, we'll just return false
    return false;
}

void Editor::updatePropertyUI() {
    // Clear existing property elements
    propertyElements.clear();
    
    // Update properties panel based on selection
    if (selection.entityIds.empty()) {
        // No selection, show default properties
        // This would show level properties
    } else if (selection.entityIds.size() == 1) {
        // Single selection, show entity properties
        const std::string& entityId = selection.entityIds[0];
        updateEntityProperties(entityId);
    } else {
        // Multiple selection, show common properties
        // This would show properties common to all selected entities
    }
}

void Editor::updateEntityProperties(const std::string& entityId) {
    // This would create UI elements for editing entity properties
    // For now, we'll just log the action
    std::cout << "Updating properties for entity: " << entityId << std::endl;
}

void Editor::initializePlaytest() {
    // This would initialize the playtest state
    // For now, we'll just log the action
    std::cout << "Initializing playtest" << std::endl;
}

void Editor::cleanupPlaytest() {
    // This would clean up the playtest state
    // For now, we'll just log the action
    std::cout << "Cleaning up playtest" << std::endl;
}

// EditorCamera implementation
void EditorCamera::update(float deltaTime) {
    // Smooth zoom transition
    if (zoom != targetZoom) {
        float zoomDiff = targetZoom - zoom;
        zoom += zoomDiff * zoomSpeed * deltaTime;
        
        // Check if we're close enough to target
        if (fabs(zoomDiff) < 0.01f) {
            zoom = targetZoom;
        }
    }
}

void EditorCamera::setZoom(float zoom) {
    this->zoom = std::max(0.1f, std::min(zoom, 5.0f));
    targetZoom = this->zoom;
}

void EditorCamera::zoomAt(float zoom, float mouseX, float mouseY) {
    // Calculate world position under mouse
    float worldX = (mouseX - 400) / this->zoom + x; // Assuming 800x600 window
    float worldY = (mouseY - 300) / this->zoom + y;
    
    // Set new zoom
    setZoom(zoom);
    
    // Adjust camera position to keep mouse point at same world position
    x = worldX - (mouseX - 400) / this->zoom;
    y = worldY - (mouseY - 300) / this->zoom;
}

// EditorSelection implementation
void EditorSelection::clear() {
    entityIds.clear();
    multiSelect = false;
    dragSelect = false;
    dragStartX = 0;
    dragStartY = 0;
    dragEndX = 0;
    dragEndY = 0;
}

bool EditorSelection::isEmpty() const {
    return entityIds.empty();
}

bool EditorSelection::contains(const std::string& entityId) const {
    return std::find(entityIds.begin(), entityIds.end(), entityId) != entityIds.end();
}

void EditorSelection::add(const std::string& entityId) {
    if (!contains(entityId)) {
        entityIds.push_back(entityId);
    }
}

void EditorSelection::remove(const std::string& entityId) {
    auto it = std::find(entityIds.begin(), entityIds.end(), entityId);
    if (it != entityIds.end()) {
        entityIds.erase(it);
    }
}

void EditorSelection::toggle(const std::string& entityId) {
    if (contains(entityId)) {
        remove(entityId);
    } else {
        add(entityId);
    }
}