#ifndef UIMANAGER_H
#define UIMANAGER_H

#include <SDL2/SDL.h>
#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <map>

// Forward declarations
class SDL_Renderer;
class ResourceManager;
class InputManager;
struct TTF_Font;

// UI Element Types
enum UIElementType {
    UI_ELEMENT_BUTTON,
    UI_ELEMENT_LABEL,
    UI_ELEMENT_TEXTBOX,
    UI_ELEMENT_CHECKBOX,
    UI_ELEMENT_SLIDER,
    UI_ELEMENT_PANEL,
    UI_ELEMENT_WINDOW,
    UI_ELEMENT_MENU,
    UI_ELEMENT_RADAR,
    UI_ELEMENT_PROGRESS_BAR,
    UI_ELEMENT_LIST,
    UI_ELEMENT_TAB
};

// UI Animation Types
enum UIAnimationType {
    UI_ANIM_NONE,
    UI_ANIM_FADE_IN,
    UI_ANIM_FADE_OUT,
    UI_ANIM_SLIDE_IN,
    UI_ANIM_SLIDE_OUT,
    UI_ANIM_SCALE_IN,
    UI_ANIM_SCALE_OUT,
    UI_ANIM_PULSE,
    UI_ANIM_ROTATE,
    UI_ANIM_HOLOGRAM
};

// UI Alignment
enum UIAlignment {
    UI_ALIGN_LEFT,
    UI_ALIGN_CENTER,
    UI_ALIGN_RIGHT,
    UI_ALIGN_TOP,
    UI_ALIGN_BOTTOM,
    UI_ALIGN_TOP_LEFT,
    UI_ALIGN_TOP_RIGHT,
    UI_ALIGN_BOTTOM_LEFT,
    UI_ALIGN_BOTTOM_RIGHT
};

// Base UI Element class
class UIElement {
    // Make UIManager a friend so it can access protected members
    friend class UIManager;
    
public:
    UIElement(const std::string& id, const std::string& name, UIElementType type, InputManager* inputManager);
    
protected:
    std::string id;
    std::string name;
    UIElementType type;
    
    // Position and size
    float x, y;
    float width, height;
    float pivotX, pivotY;
    
    // Visual properties
    SDL_Color color;
    SDL_Color hoverColor;
    SDL_Color disabledColor;
    SDL_Color borderColor;
    SDL_Color backgroundColor;
    float borderWidth;
    float cornerRadius;
    
    // State
    bool enabled;
    bool visible;
    bool focused;
    bool hovered;
    bool pressed;
    
    // Animation
    UIAnimationType animationType;
    float animationTime;
    float animationDuration;
    bool animationActive;
    
    // Parent and children
    UIElement* parent;
    std::vector<std::unique_ptr<UIElement>> children;
    
    // Event handlers
    std::function<void()> onClick;
    std::function<void()> onHover;
    std::function<void()> onUnhover;
    std::function<void()> onFocus;
    std::function<void()> onBlur;
    std::function<void(bool)> onToggle;
    std::function<void(float)> onValueChange;
    
    // Input manager reference
    InputManager* inputManager;
    
public:
    
    virtual ~UIElement();
    
    // Core methods
    virtual bool init() = 0;
    virtual void cleanup() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render(SDL_Renderer* renderer) = 0;
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event) = 0;
    virtual bool isPointInside(float px, float py) const = 0;
    
    // State management
    void setEnabled(bool enabled);
    void setVisible(bool visible);
    void setFocused(bool focused);
    void setHovered(bool hovered);
    void setPressed(bool pressed);
    
    bool isEnabled() const { return enabled; }
    bool isVisible() const { return visible; }
    bool isFocused() const { return focused; }
    bool isHovered() const { return hovered; }
    bool isPressed() const { return pressed; }
    
    // Position and size
    void setPosition(float x, float y);
    void setSize(float width, float height);
    void setPivot(float pivotX, float pivotY);
    void setBounds(float x, float y, float width, float height);
    
    float getX() const { return x; }
    float getY() const { return y; }
    float getWidth() const { return width; }
    float getHeight() const { return height; }
    float getPivotX() const { return pivotX; }
    float getPivotY() const { return pivotY; }
    
    // Visual properties
    void setColor(const SDL_Color& color);
    void setHoverColor(const SDL_Color& color);
    void setDisabledColor(const SDL_Color& color);
    void setBorderColor(const SDL_Color& color);
    void setBackgroundColor(const SDL_Color& color);
    void setBorderWidth(float width);
    void setCornerRadius(float radius);
    
    const SDL_Color& getColor() const { return color; }
    const SDL_Color& getHoverColor() const { return hoverColor; }
    const SDL_Color& getDisabledColor() const { return disabledColor; }
    const SDL_Color& getBorderColor() const { return borderColor; }
    const SDL_Color& getBackgroundColor() const { return backgroundColor; }
    float getBorderWidth() const { return borderWidth; }
    float getCornerRadius() const { return cornerRadius; }
    
    // Animation
    void setAnimation(UIAnimationType type, float duration);
    void startAnimation();
    void stopAnimation();
    bool isAnimating() const { return animationActive; }
    
    // Hierarchy
    void addChild(std::unique_ptr<UIElement> child);
    void removeChild(const std::string& id);
    UIElement* getChild(const std::string& id) const;
    UIElement* getParent() const { return parent; }
    void setParent(UIElement* parent);
    
    // Event handlers
    void setOnClick(std::function<void()> callback);
    void setOnHover(std::function<void()> callback);
    void setOnUnhover(std::function<void()> callback);
    void setOnFocus(std::function<void()> callback);
    void setOnBlur(std::function<void()> callback);
    void setOnToggle(std::function<void(bool)> callback);
    void setOnValueChange(std::function<void(float)> callback);
    
    // Utility methods
    virtual void bringToFront();
    virtual void sendToBack();
    virtual void setZIndex(int zIndex);
    int getZIndex() const;
    
    // Transform helpers
    virtual void move(float dx, float dy);
    virtual void scale(float sx, float sy);
    virtual void rotate(float angle);
    
    // Debug
    virtual void renderDebugInfo(SDL_Renderer* renderer);
    
protected:
    int zIndex;
    float rotation;
    float scaleX, scaleY;
    
    // Animation helpers
    void updateAnimation(float deltaTime);
    void applyAnimationTransform();
    
    // Event helpers
    void triggerClick();
    void triggerHover();
    void triggerUnhover();
    void triggerFocus();
    void triggerBlur();
    void triggerToggle(bool state);
    void triggerValueChange(float value);
};

// Button UI Element
class UIButton : public UIElement {
private:
    std::string text;
    TTF_Font* font;
    SDL_Color textColor;
    SDL_Color hoverTextColor;
    SDL_Color disabledTextColor;
    bool toggleMode;
    bool toggleState;
    
public:
    UIButton(const std::string& id, const std::string& name, InputManager* inputManager);
    ~UIButton();
    
    bool init() override;
    void cleanup() override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;
    bool handleEvent(const SDL_Event& event) override;
    bool isPointInside(float px, float py) const override;
    
    // Button-specific properties
    void setText(const std::string& text);
    void setFont(TTF_Font* font);
    void setTextColor(const SDL_Color& color);
    void setHoverTextColor(const SDL_Color& color);
    void setDisabledTextColor(const SDL_Color& color);
    void setToggleMode(bool enabled);
    void setToggleState(bool state);
    
    const std::string& getText() const { return text; }
    TTF_Font* getFont() const { return font; }
    const SDL_Color& getTextColor() const { return textColor; }
    const SDL_Color& getHoverTextColor() const { return hoverTextColor; }
    const SDL_Color& getDisabledTextColor() const { return disabledTextColor; }
    bool isToggleMode() const { return toggleMode; }
    bool getToggleState() const { return toggleState; }
};

// Label UI Element
class UILabel : public UIElement {
private:
    std::string text;
    TTF_Font* font;
    SDL_Color textColor;
    UIAlignment alignment;
    bool autoSize;
    float wrapWidth;
    
public:
    UILabel(const std::string& id, const std::string& name, InputManager* inputManager);
    ~UILabel();
    
    bool init() override;
    void cleanup() override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;
    bool handleEvent(const SDL_Event& event) override;
    bool isPointInside(float px, float py) const override;
    
    // Label-specific properties
    void setText(const std::string& text);
    void setFont(TTF_Font* font);
    void setTextColor(const SDL_Color& color);
    void setAlignment(UIAlignment alignment);
    void setAutoSize(bool enabled);
    void setWrapWidth(float width);
    
    const std::string& getText() const { return text; }
    TTF_Font* getFont() const { return font; }
    const SDL_Color& getTextColor() const { return textColor; }
    UIAlignment getAlignment() const { return alignment; }
    bool isAutoSize() const { return autoSize; }
    float getWrapWidth() const { return wrapWidth; }
    
    // Auto-size calculation
    void calculateAutoSize();
};

// Panel UI Element
class UIPanel : public UIElement {
private:
    bool clipContent;
    SDL_Rect clipRect;
    
public:
    UIPanel(const std::string& id, const std::string& name, InputManager* inputManager);
    ~UIPanel();
    
    bool init() override;
    void cleanup() override;
    void update(float deltaTime) override;
    void render(SDL_Renderer* renderer) override;
    bool handleEvent(const SDL_Event& event) override;
    bool isPointInside(float px, float py) const override;
    
    // Panel-specific properties
    void setClipContent(bool enabled);
    void setClipRect(const SDL_Rect& rect);
    
    bool getClipContent() const { return clipContent; }
    const SDL_Rect& getClipRect() const { return clipRect; }
};

// UIManager class
class UIManager {
private:
    SDL_Renderer* renderer;
    ResourceManager* resourceManager;
    InputManager* inputManager;
    
    // UI Elements
    std::vector<std::unique_ptr<UIElement>> rootElements;
    std::map<std::string, UIElement*> elementMap;
    
    // Focus management
    UIElement* focusedElement;
    UIElement* hoveredElement;
    UIElement* pressedElement;
    
    // UI Theme
    struct UITheme {
        SDL_Color primaryColor;
        SDL_Color secondaryColor;
        SDL_Color accentColor;
        SDL_Color backgroundColor;
        SDL_Color borderColor;
        SDL_Color textColor;
        SDL_Color disabledColor;
        float defaultBorderWidth;
        float defaultCornerRadius;
        TTF_Font* defaultFont;
        
        UITheme() : defaultBorderWidth(2.0f), defaultCornerRadius(4.0f), defaultFont(nullptr) {
            primaryColor = {0, 229, 255, 255};     // Neon cyan
            secondaryColor = {255, 209, 102, 255}; // Neon orange
            accentColor = {155, 107, 255, 255};    // Purple
            backgroundColor = {10, 12, 15, 200};   // Dark translucent
            borderColor = {0, 229, 255, 100};      // Cyan border
            textColor = {230, 247, 255, 255};      // Light text
            disabledColor = {100, 100, 100, 255};  // Gray
        }
    } theme;
    
    // UI Animation system
    struct UIAnimation {
        UIElement* element;
        UIAnimationType type;
        float startTime;
        float duration;
        bool active;
        
        UIAnimation(UIElement* elem, UIAnimationType t, float start, float dur)
            : element(elem), type(t), startTime(start), duration(dur), active(true) {}
    };
    
    std::vector<UIAnimation> activeAnimations;
    
public:
    UIManager(SDL_Renderer* renderer, ResourceManager* resourceManager, InputManager* inputManager);
    ~UIManager();
    
    bool init();
    void cleanup();
    
    // UI Element management
    UIElement* createElement(const std::string& id, const std::string& name, UIElementType type);
    UIElement* getElement(const std::string& id) const;
    void removeElement(const std::string& id);
    void clearElements();
    
    // Root element management
    void addRootElement(std::unique_ptr<UIElement> element);
    void removeRootElement(const std::string& id);
    UIElement* getRootElement(const std::string& id) const;
    
    // Focus and input handling
    void setFocusedElement(UIElement* element);
    UIElement* getFocusedElement() const { return focusedElement; }
    
    void setHoveredElement(UIElement* element);
    UIElement* getHoveredElement() const { return hoveredElement; }
    
    void setPressedElement(UIElement* element);
    UIElement* getPressedElement() const { return pressedElement; }
    
    // Update and render
    void update(float deltaTime);
    void render();
    
    // Event handling
    bool handleEvent(const SDL_Event& event);
    
    // Theme management
    void setTheme(const UITheme& theme);
    const UITheme& getTheme() const { return theme; }
    
    // Animation management
    void startAnimation(UIElement* element, UIAnimationType type, float duration);
    void stopAnimation(UIElement* element);
    void updateAnimations(float deltaTime);
    
    // UI Factory methods
    std::unique_ptr<UIButton> createButton(const std::string& id, const std::string& text, float x, float y, float width, float height);
    std::unique_ptr<UILabel> createLabel(const std::string& id, const std::string& text, float x, float y, TTF_Font* font = nullptr);
    std::unique_ptr<UIPanel> createPanel(const std::string& id, float x, float y, float width, float height);
    
    // Layout helpers
    void centerElement(UIElement* element);
    void alignElement(UIElement* element, UIAlignment alignment, float offsetX = 0, float offsetY = 0);
    void arrangeElementsHorizontally(std::vector<UIElement*>& elements, float startX, float startY, float spacing = 10);
    void arrangeElementsVertically(std::vector<UIElement*>& elements, float startX, float startY, float spacing = 10);
    
    // Debug
    void renderDebugInfo();
    void printElementTree();
    
private:
    // Helper methods
    void printElementRecursive(UIElement* element, int depth);
    
    // Statistics
    size_t getElementCount() const { return elementMap.size(); }
    size_t getRootElementCount() const { return rootElements.size(); }
    
private:
    // Helper methods
    void updateElementZIndices();
    void sortElementsByZIndex();
    void cleanupElement(UIElement* element);
    void registerElement(UIElement* element);
    void unregisterElement(UIElement* element);
    
    // Theme application
    void applyThemeToElement(UIElement* element);
    
    // Input handling helpers
    void handleMouseMotion(const SDL_MouseMotionEvent& event);
    void handleMouseButton(const SDL_MouseButtonEvent& event);
    void handleKeyboard(const SDL_KeyboardEvent& event);
    void handleTextInput(const SDL_TextInputEvent& event);
    
    // Element lookup
    UIElement* getElementAtPosition(float x, float y);
};

#endif // UIMANAGER_H