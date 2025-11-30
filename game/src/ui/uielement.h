#ifndef UIELEMENT_H
#define UIELEMENT_H

#include <SDL2/SDL.h>
#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <map>

// Forward declarations
class InputManager;
class UIManager;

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
    UIElement(const std::string& id, const std::string& name, UIElementType type, InputManager* inputManager);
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
    
    // Getters
    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }
    UIElementType getType() const { return type; }
    
protected:
    int zIndex;
    float rotation;
    float scaleX, scaleY;
    float alpha; // For fade animations
    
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

#endif // UIELEMENT_H