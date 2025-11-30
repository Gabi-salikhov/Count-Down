#ifndef EDITOR_H
#define EDITOR_H

#include <SDL2/SDL.h>
#include <memory>
#include <vector>
#include <string>
#include <map>
#include <stack>
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include "../core/windowmanager.h"
#include "../ui/uielement.h"
#include "../ui/panel.h"
#include "../ui/button.h"
#include "../ui/label.h"

// Forward declarations
class GameState;
class Entity;
class Level;

// Entity types for the editor
enum EntityType {
    ENTITY_PLAYER,
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_HEAVY,
    ENEMY_SNIPER,
    ENEMY_WAVE,
    POWERUP_SPEED,
    POWERUP_HEALTH,
    POWERUP_WEAPON,
    POWERUP_SHIELD,
    HAZARD_OBSTACLE,
    HAZARD_LASER,
    SPAWN_POINT,
    CHECKPOINT,
    ENTITY_COUNT
};

// Editor modes
enum EditorMode {
    EDIT_MODE_PLACE,
    EDIT_MODE_SELECT,
    EDIT_MODE_MOVE,
    EDIT_MODE_ROTATE,
    EDIT_MODE_SCALE,
    EDIT_MODE_DELETE,
    EDIT_MODE_PROPERTIES
};

// Editor grid settings
struct EditorGrid {
    bool enabled;
    float size;
    bool snap;
    float opacity;
    SDL_Color color;
};

// Editor camera
struct EditorCamera {
    float x;
    float y;
    float zoom;
    float targetZoom;
    float zoomSpeed;
    
    void update(float deltaTime);
    void setZoom(float zoom);
    void zoomAt(float zoom, float mouseX, float mouseY);
};

// Editor selection
struct EditorSelection {
    std::vector<std::string> entityIds;
    bool multiSelect;
    bool dragSelect;
    float dragStartX;
    float dragStartY;
    float dragEndX;
    float dragEndY;
    
    void clear();
    bool isEmpty() const;
    bool contains(const std::string& entityId) const;
    void add(const std::string& entityId);
    void remove(const std::string& entityId);
    void toggle(const std::string& entityId);
};

// Editor command interface (for undo/redo)
class EditorCommand {
public:
    virtual ~EditorCommand() = default;
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string getDescription() const = 0;
};

// Editor class
class Editor {
private:
    // Core components
    std::shared_ptr<UIManager> uiManager;
    std::shared_ptr<InputManager> inputManager;
    std::shared_ptr<WindowManager> windowManager;
    
    // Editor state
    EditorMode mode;
    EditorGrid grid;
    EditorCamera camera;
    EditorSelection selection;
    
    // Level data
    std::shared_ptr<Level> currentLevel;
    std::string currentLevelPath;
    
    // UI components
    std::unique_ptr<Panel> mainPanel;
    std::unique_ptr<Panel> toolbarPanel;
    std::unique_ptr<Panel> propertiesPanel;
    std::unique_ptr<Panel> entityPalettePanel;
    std::unique_ptr<Panel> timelinePanel;
    
    // Toolbar buttons
    std::map<EditorMode, std::unique_ptr<Button>> modeButtons;
    std::map<EntityType, std::unique_ptr<Button>> entityButtons;
    
    // Properties UI
    std::map<std::string, std::unique_ptr<UIElement>> propertyElements;
    
    // Undo/redo system
    std::stack<std::unique_ptr<EditorCommand>> undoStack;
    std::stack<std::unique_ptr<EditorCommand>> redoStack;
    int maxUndoSteps;
    
    // Editor settings
    bool showGrid;
    bool showHelpers;
    bool snapToGrid;
    float gridSize;
    
    // Mouse state
    bool mouseDown;
    float mouseX;
    float mouseY;
    float worldMouseX;
    float worldMouseY;
    
    // Entity placement
    EntityType selectedEntityType;
    bool placingEntity;
    float entityPreviewX;
    float entityPreviewY;
    
    // Playtest state
    bool playtesting;
    std::shared_ptr<GameState> playtestState;
    
public:
    Editor(std::shared_ptr<UIManager> uiManager, 
           std::shared_ptr<InputManager> inputManager, 
           std::shared_ptr<WindowManager> windowManager);
    
    ~Editor();
    
    // Core methods
    bool init();
    void cleanup();
    void update(float deltaTime);
    void render(SDL_Renderer* renderer);
    
    // Input handling
    bool handleEvent(const SDL_Event& event);
    
    // Level management
    bool newLevel();
    bool openLevel(const std::string& path);
    bool saveLevel(const std::string& path);
    bool saveLevelAs(const std::string& path);
    bool closeLevel();
    
    // Editor mode management
    void setMode(EditorMode mode);
    EditorMode getMode() const { return mode; }
    
    // Entity management
    void placeEntity(EntityType type, float x, float y);
    void deleteEntity(const std::string& entityId);
    void moveEntity(const std::string& entityId, float newX, float newY);
    void rotateEntity(const std::string& entityId, float angle);
    void scaleEntity(const std::string& entityId, float scaleX, float scaleY);
    
    // Selection management
    void clearSelection();
    void selectEntity(const std::string& entityId);
    void deselectEntity(const std::string& entityId);
    void toggleEntitySelection(const std::string& entityId);
    void selectAll();
    void invertSelection();
    
    // Camera management
    void resetCamera();
    void setCameraPosition(float x, float y);
    void zoomCamera(float zoom);
    void panCamera(float dx, float dy);
    
    // Grid management
    void setGridEnabled(bool enabled);
    void setGridSize(float size);
    void setGridSnap(bool snap);
    void setGridOpacity(float opacity);
    void setGridColor(const SDL_Color& color);
    
    // Undo/Redo management
    void undo();
    void redo();
    void clearUndoHistory();
    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }
    
    // Playtest management
    void startPlaytest();
    void stopPlaytest();
    bool isPlaytesting() const { return playtesting; }
    
    // Settings management
    void setShowGrid(bool show);
    void setShowHelpers(bool show);
    void setSnapToGrid(bool snap);
    void setGridSize(float size);
    
    // Helper methods
    void worldToScreen(float worldX, float worldY, float& screenX, float& screenY) const;
    void screenToWorld(float screenX, float screenY, float& worldX, float& worldY) const;
    bool screenToWorldRect(float screenX, float screenY, float screenW, float screenH, 
                          float& worldX, float& worldY, float& worldW, float& worldH) const;
    
    // Entity creation helpers
    std::string generateEntityId(EntityType type);
    std::string getEntityName(EntityType type) const;
    SDL_Color getEntityColor(EntityType type) const;
    
    // UI creation helpers
    void createMainPanel();
    void createToolbarPanel();
    void createPropertiesPanel();
    void createEntityPalettePanel();
    void createTimelinePanel();
    
    // Command creation helpers
    void executeCommand(std::unique_ptr<EditorCommand> command);
    
private:
    // Internal helper methods
    void updateMousePosition();
    void updateEntityPreview();
    void renderEntityPreview(SDL_Renderer* renderer);
    void renderSelectionBox(SDL_Renderer* renderer);
    void renderGrid(SDL_Renderer* renderer);
    void renderHelpers(SDL_Renderer* renderer);
    
    // Entity placement helpers
    void startEntityPlacement(EntityType type);
    void cancelEntityPlacement();
    void confirmEntityPlacement();
    
    // Selection helpers
    void updateSelectionFromDrag();
    bool isPointInSelection(float x, float y) const;
    
    // Property update helpers
    void updatePropertyUI();
    void updateEntityProperties(const std::string& entityId);
    
    // Playtest helpers
    void initializePlaytest();
    void cleanupPlaytest();
};

#endif // EDITOR_H