#ifndef EDITORSTATE_H
#define EDITORSTATE_H

#include "../core/statemanager.h"
#include "../core/uimanager.h"
#include "../core/inputmanager.h"
#include <memory>
#include <vector>
#include <stack>
#include <string>

// Editor entity types
enum EditorEntityType {
    ENTITY_PLAYER,
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_HEAVY,
    ENEMY_BOSS,
    POWERUP_SPEED,
    POWERUP_SHIELD,
    POWERUP_MULTIPLIER,
    POWERUP_TIME,
    POWERUP_WEAPON,
    SPAWN_POINT,
    HAZARD_OBSTACLE,
    HAZARD_LASER,
    HAZARD_MINES,
    BACKGROUND_ELEMENT,
    TRIGGER_ZONE,
    COUNTDOWN_TIMER,
    SCORE_MULTIPLIER,
    WEAPON_UPGRADE,
    CUSTOM_ENTITY
};

// Editor grid settings
struct EditorGrid {
    bool enabled;
    int size;
    bool snapToGrid;
    bool showGrid;
    float opacity;
    
    EditorGrid() : enabled(true), size(32), snapToGrid(true), showGrid(true), opacity(0.3f) {}
};

// Editor layer
struct EditorLayer {
    std::string name;
    bool visible;
    bool locked;
    float opacity;
    std::vector<std::unique_ptr<class EditorEntity>> entities;
    
    EditorLayer(const std::string& n) : name(n), visible(true), locked(false), opacity(1.0f) {}
};

// Editor entity
class EditorEntity {
private:
    std::string id;
    EditorEntityType type;
    float x, y;
    float width, height;
    float rotation;
    float scale;
    float alpha;
    SDL_Color color;
    
    // Entity-specific properties
    std::map<std::string, std::string> properties;
    
    // Visual properties
    bool selected;
    bool hovered;
    bool dragging;
    float dragOffsetX, dragOffsetY;
    
    // Animation
    float pulseTime;
    float hoverScale;
    
public:
    EditorEntity(const std::string& id, EditorEntityType type);
    virtual ~EditorEntity();
    
    // Core methods
    virtual void update(float deltaTime);
    virtual void render(SDL_Renderer* renderer);
    virtual void renderSelected(SDL_Renderer* renderer);
    virtual void renderHovered(SDL_Renderer* renderer);
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event);
    virtual bool isPointInside(float px, float py) const;
    
    // Grid snapping
    virtual void snapToGrid(const EditorGrid& grid);
    
    // Serialization
    virtual void serialize(std::ostream& stream) const;
    virtual void deserialize(std::istream& stream);
    
    // Entity-specific methods
    virtual void createPreviewTexture(SDL_Renderer* renderer);
    virtual void updateProperties();
    virtual void applyProperties();
    
    // Getters and setters
    const std::string& getId() const { return id; }
    EditorEntityType getType() const { return type; }
    
    void setPosition(float x, float y);
    void setSize(float width, float height);
    void setRotation(float rotation);
    void setScale(float scale);
    void setAlpha(float alpha);
    void setColor(const SDL_Color& color);
    
    float getX() const { return x; }
    float getY() const { return y; }
    float getWidth() const { return width; }
    float getHeight() const { return height; }
    float getRotation() const { return rotation; }
    float getScale() const { return scale; }
    float getAlpha() const { return alpha; }
    const SDL_Color& getColor() const { return color; }
    
    void setSelected(bool selected);
    void setHovered(bool hovered);
    void setDragging(bool dragging);
    
    bool isSelected() const { return selected; }
    bool isHovered() const { return hovered; }
    bool isDragging() const { return dragging; }
    
    // Property management
    void setProperty(const std::string& key, const std::string& value);
    std::string getProperty(const std::string& key, const std::string& defaultValue = "") const;
    void removeProperty(const std::string& key);
    const std::map<std::string, std::string>& getProperties() const { return properties; }
    
    // Visual effects
    void updatePulse(float deltaTime);
    float getPulseScale() const { return 1.0f + sin(pulseTime) * 0.1f; }
    
    // Dragging
    void startDrag(float mouseX, float mouseY);
    void updateDrag(float mouseX, float mouseY);
    void endDrag();
    
    // Factory method
    static std::unique_ptr<EditorEntity> createEntity(EditorEntityType type, const std::string& id);
    
protected:
    // Preview texture
    SDL_Texture* previewTexture;
    
    // Entity-specific rendering
    virtual void renderEntity(SDL_Renderer* renderer);
    virtual void renderSelection(SDL_Renderer* renderer);
    virtual void renderHover(SDL_Renderer* renderer);
    
    // Entity-specific serialization
    virtual void serializeEntity(std::ostream& stream) const;
    virtual void deserializeEntity(std::istream& stream);
    
    // Entity-specific properties
    virtual void updateEntityProperties();
    virtual void applyEntityProperties();
};

// Editor command (for undo/redo)
class EditorCommand {
public:
    virtual ~EditorCommand() {}
    virtual void execute() = 0;
    virtual void undo() = 0;
    virtual std::string getDescription() const = 0;
};

// Editor state
class EditorState : public GameState {
private:
    // Editor state
    bool editorRunning;
    bool editorPaused;
    bool showGrid;
    bool snapToGrid;
    bool showHelp;
    bool showProperties;
    bool showLayers;
    bool showPalette;
    bool showTimeline;
    
    // Current tool
    EditorEntityType currentTool;
    EditorEntity* selectedEntity;
    EditorEntity* hoveredEntity;
    
    // Editor grid
    EditorGrid grid;
    
    // Editor layers
    std::vector<std::unique_ptr<EditorLayer>> layers;
    EditorLayer* currentLayer;
    
    // Editor entities
    std::vector<std::unique_ptr<EditorEntity>> entities;
    std::string nextEntityId;
    
    // Undo/redo system
    std::stack<std::unique_ptr<EditorCommand>> undoStack;
    std::stack<std::unique_ptr<EditorCommand>> redoStack;
    int maxUndoSteps;
    
    // Camera
    float cameraX, cameraY;
    float cameraZoom;
    float cameraTargetZoom;
    bool cameraDragging;
    float cameraDragStartX, cameraDragStartY;
    
    // Selection
    std::vector<EditorEntity*> selectedEntities;
    bool multiSelectMode;
    float selectionStartX, selectionStartY;
    float selectionEndX, selectionEndY;
    bool selecting;
    
    // UI Elements
    std::unique_ptr<UIElement> editorPanel;
    std::unique_ptr<UIElement> toolbarPanel;
    std::unique_ptr<UIElement> propertiesPanel;
    std::unique_ptr<UIElement> layersPanel;
    std::unique_ptr<UIElement> palettePanel;
    std::unique_ptr<UIElement> timelinePanel;
    std::unique_ptr<UIElement> viewportPanel;
    
    // Toolbar buttons
    std::vector<std::unique_ptr<UIButton>> toolButtons;
    std::unique_ptr<UIButton> selectButton;
    std::unique_ptr<UIButton> moveButton;
    std::unique_ptr<UIButton> rotateButton;
    std::unique_ptr<UIButton> scaleButton;
    std::unique_ptr<UIButton> deleteButton;
    std::unique_ptr<UIButton> gridButton;
    std::unique_ptr<UIButton> snapButton;
    std::unique_ptr<UIButton> playButton;
    std::unique_ptr<UIButton> saveButton;
    std::unique_ptr<UIButton> loadButton;
    std::unique_ptr<UIButton> newButton;
    std::unique_ptr<UIButton> undoButton;
    std::unique_ptr<UIButton> redoButton;
    
    // Properties UI
    std::vector<std::unique_ptr<UIElement>> propertyControls;
    std::unique_ptr<UILabel> entityNameLabel;
    std::unique_ptr<UILabel> entityTypeLabel;
    std::unique_ptr<UILabel> positionLabel;
    std::unique_ptr<UILabel> sizeLabel;
    std::unique_ptr<UILabel> rotationLabel;
    std::unique_ptr<UILabel> scaleLabel;
    std::unique_ptr<UILabel> alphaLabel;
    
    // Layer UI
    std::vector<std::unique_ptr<UIElement>> layerControls;
    std::unique_ptr<UIButton> addLayerButton;
    std::unique_ptr<UIButton> removeLayerButton;
    std::unique_ptr<UIButton> moveLayerUpButton;
    std::unique_ptr<UIButton> moveLayerDownButton;
    
    // Palette UI
    std::vector<std::unique_ptr<UIElement>> paletteItems;
    std::unique_ptr<UILabel> paletteTitle;
    
    // Timeline UI
    std::unique_ptr<UIElement> timelinePanel;
    std::unique_ptr<UIElement> timelineRuler;
    std::unique_ptr<UIElement> timelineContent;
    std::vector<std::unique_ptr<UIElement>> timelineMarkers;
    
    // Viewport
    float viewportX, viewportY;
    float viewportWidth, viewportHeight;
    float viewportZoom;
    
    // Current level
    std::string currentLevelPath;
    std::string currentLevelName;
    bool levelModified;
    
    // Input handling
    bool handleEditorInput();
    bool handleViewportInput();
    bool handleToolbarInput();
    bool handlePropertiesInput();
    bool handleLayersInput();
    bool handlePaletteInput();
    bool handleTimelineInput();
    
    // Entity management
    EditorEntity* createEntity(EditorEntityType type, float x, float y);
    void deleteEntity(EditorEntity* entity);
    void duplicateEntity(EditorEntity* entity);
    void moveEntity(EditorEntity* entity, float newX, float newY);
    void resizeEntity(EditorEntity* entity, float newWidth, float newHeight);
    void rotateEntity(EditorEntity* entity, float newRotation);
    void scaleEntity(EditorEntity* entity, float newScale);
    
    // Selection management
    void clearSelection();
    void selectEntity(EditorEntity* entity, bool addToSelection = false);
    void deselectEntity(EditorEntity* entity);
    void selectAll();
    void invertSelection();
    void deleteSelected();
    
    // Layer management
    void addLayer(const std::string& name);
    void removeLayer(EditorLayer* layer);
    void moveLayerUp(EditorLayer* layer);
    void moveLayerDown(EditorLayer* layer);
    void setCurrentLayer(EditorLayer* layer);
    
    // Camera management
    void updateCamera(float deltaTime);
    void resetCamera();
    void zoomCamera(float delta);
    void panCamera(float dx, float dy);
    
    // Grid management
    void updateGrid();
    void drawGrid();
    
    // Viewport management
    void updateViewport();
    void drawViewport();
    void drawViewportBorder();
    
    // Rendering
    void renderEditor();
    void renderViewport();
    void renderToolbar();
    void renderProperties();
    void renderLayers();
    void renderPalette();
    void renderTimeline();
    void renderCursor();
    void renderSelectionBox();
    void renderGrid();
    
    // Level management
    void newLevel();
    void saveLevel();
    void loadLevel();
    void exportLevel();
    void importLevel();
    
    // Undo/redo management
    void executeCommand(std::unique_ptr<EditorCommand> command);
    void undo();
    void redo();
    void clearUndoRedo();
    bool canUndo() const { return !undoStack.empty(); }
    bool canRedo() const { return !redoStack.empty(); }
    
    // Command creation
    std::unique_ptr<EditorCommand> createMoveCommand(EditorEntity* entity, float oldX, float oldY, float newX, float newY);
    std::unique_ptr<EditorCommand> createResizeCommand(EditorEntity* entity, float oldWidth, float oldHeight, float newWidth, float newHeight);
    std::unique_ptr<EditorCommand> createRotateCommand(EditorEntity* entity, float oldRotation, float newRotation);
    std::unique_ptr<EditorCommand> createScaleCommand(EditorEntity* entity, float oldScale, float newScale);
    std::unique_ptr<EditorCommand> createDeleteCommand(EditorEntity* entity);
    std::unique_ptr<EditorCommand> createCreateCommand(EditorEntity* entity);
    
    // UI creation
    void createToolbar();
    void createPropertiesPanel();
    void createLayersPanel();
    void createPalettePanel();
    void createTimelinePanel();
    void createViewportPanel();
    
    // UI event handlers
    void onToolButtonClicked(EditorEntityType type);
    void onSelectButtonClicked();
    void onMoveButtonClicked();
    void onRotateButtonClicked();
    void onScaleButtonClicked();
    void onDeleteButtonClicked();
    void onGridButtonClicked();
    void onSnapButtonClicked();
    void onPlayButtonClicked();
    void onSaveButtonClicked();
    void onLoadButtonClicked();
    void onNewButtonClicked();
    void onUndoButtonClicked();
    void onRedoButtonClicked();
    
    // Property event handlers
    void onEntityNameChanged(const std::string& name);
    void onPositionChanged(float x, float y);
    void onSizeChanged(float width, float height);
    void onRotationChanged(float rotation);
    void onScaleChanged(float scale);
    void onAlphaChanged(float alpha);
    
    // Layer event handlers
    void onAddLayerClicked();
    void onRemoveLayerClicked();
    void onMoveLayerUpClicked();
    void onMoveLayerDownClicked();
    void onLayerVisibilityToggled(EditorLayer* layer);
    void onLayerLockedToggled(EditorLayer* layer);
    
    // Palette event handlers
    void onPaletteItemClicked(EditorEntityType type);
    
    // Timeline event handlers
    void onTimelineMarkerClicked(int markerId);
    void onTimelineMarkerDragged(int markerId, float newX);
    
    // Configuration
    void loadEditorConfiguration();
    void saveEditorConfiguration();
    
    // Debug
    void renderDebugInfo();
    void printEditorStats();
    
public:
    EditorState(App* app, GameStateManager* stateManager);
    ~EditorState();
    
    bool init() override;
    void cleanup() override;
    
    void update(float deltaTime) override;
    void render() override;
    void handleEvent(const SDL_Event& event) override;
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    
    // Editor state management
    void startEditor();
    void pauseEditor();
    void resumeEditor();
    void stopEditor();
    
    // Entity access
    const std::vector<std::unique_ptr<EditorEntity>>& getEntities() const { return entities; }
    const std::vector<std::unique_ptr<EditorLayer>>& getLayers() const { return layers; }
    
    // Current tool
    EditorEntityType getCurrentTool() const { return currentTool; }
    void setCurrentTool(EditorEntityType tool);
    
    // Selection access
    const std::vector<EditorEntity*>& getSelectedEntities() const { return selectedEntities; }
    EditorEntity* getSelectedEntity() const { return selectedEntity; }
    
    // Layer access
    EditorLayer* getCurrentLayer() const { return currentLayer; }
    void setCurrentLayer(int index);
    
    // Camera access
    float getCameraX() const { return cameraX; }
    float getCameraY() const { return cameraY; }
    float getCameraZoom() const { return cameraZoom; }
    
    // Viewport access
    float getViewportX() const { return viewportX; }
    float getViewportY() const { return viewportY; }
    float getViewportWidth() const { return viewportWidth; }
    float getViewportHeight() const { return viewportHeight; }
    
    // Level access
    const std::string& getCurrentLevelPath() const { return currentLevelPath; }
    const std::string& getCurrentLevelName() const { return currentLevelName; }
    bool isLevelModified() const { return levelModified; }
    
    // Editor settings
    const EditorGrid& getGrid() const { return grid; }
    void setGrid(const EditorGrid& newGrid);
    
    // Entity creation
    EditorEntity* spawnEntity(EditorEntityType type, float x, float y);
    EditorEntity* spawnEntityAtMouse(EditorEntityType type);
    
    // Utility methods
    void snapToGrid(float& x, float& y) const;
    void worldToScreen(float worldX, float worldY, float& screenX, float& screenY) const;
    void screenToWorld(float screenX, float screenY, float& worldX, float& worldY) const;
    
    // Debug helpers
    void enableDebugMode();
    void disableDebugMode();
    void setDebugInfo(bool enabled);
    
private:
    bool debugMode;
    bool showDebugInfo;
    int debugFrameCount;
    float debugUpdateTime;
    float debugRenderTime;
};

#endif // EDITORSTATE_H