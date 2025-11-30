#include "uielement.h"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include "../core/app.h"
#include "../core/resourcemanager.h"
#include "../core/inputmanager.h"
#include <algorithm>

UIElement::UIElement(const std::string& id, const std::string& name, UIElementType type, InputManager* inputManager)
    : id(id), name(name), type(type), x(0), y(0), width(100), height(50), pivotX(0.5f), pivotY(0.5f),
      color({255, 255, 255, 255}), hoverColor({200, 200, 200, 255}), disabledColor({100, 100, 100, 255}),
      borderColor({255, 255, 255, 255}), backgroundColor({0, 0, 0, 0}), borderWidth(2.0f), cornerRadius(4.0f),
      enabled(true), visible(true), focused(false), hovered(false), pressed(false),
      animationType(UI_ANIM_NONE), animationTime(0), animationDuration(0), animationActive(false),
      parent(nullptr), inputManager(inputManager), zIndex(0), rotation(0), scaleX(1.0f), scaleY(1.0f), alpha(255) {
}

UIElement::~UIElement() {
    cleanup();
}

bool UIElement::init() {
    return true;
}

void UIElement::cleanup() {
    children.clear();
}

void UIElement::update(float deltaTime) {
    updateAnimation(deltaTime);
    
    for (auto& child : children) {
        child->update(deltaTime);
    }
}

void UIElement::render(SDL_Renderer* renderer) {
    if (!visible) return;
    
    // Apply transformations
    applyAnimationTransform();
    
    // Render children
    for (auto& child : children) {
        child->render(renderer);
    }
}

bool UIElement::handleEvent(const SDL_Event& event) {
    if (!enabled || !visible) return false;
    
    // Handle events for children first (top to bottom)
    for (auto& child : children) {
        if (child->handleEvent(event)) {
            return true;
        }
    }
    
    // Handle event for this element
    switch (event.type) {
        case SDL_MOUSEMOTION: {
            float mouseX = static_cast<float>(event.motion.x);
            float mouseY = static_cast<float>(event.motion.y);
            bool wasHovered = hovered;
            bool isHovered = isPointInside(mouseX, mouseY);
            
            if (isHovered != wasHovered) {
                setHovered(isHovered);
            }
            
            return isHovered;
        }
        
        case SDL_MOUSEBUTTONDOWN: {
            if (event.button.button == SDL_BUTTON_LEFT) {
                float mouseX = static_cast<float>(event.button.x);
                float mouseY = static_cast<float>(event.button.y);
                
                if (isPointInside(mouseX, mouseY)) {
                    setPressed(true);
                    return true;
                }
            }
            break;
        }
        
        case SDL_MOUSEBUTTONUP: {
            if (event.button.button == SDL_BUTTON_LEFT) {
                if (pressed && isPointInside(static_cast<float>(event.button.x), static_cast<float>(event.button.y))) {
                    triggerClick();
                }
                setPressed(false);
                return true;
            }
            break;
        }
        
        case SDL_KEYDOWN: {
            if (focused) {
                switch (event.key.keysym.sym) {
                    case SDLK_RETURN:
                    case SDLK_SPACE:
                        triggerClick();
                        return true;
                }
            }
            break;
        }
    }
    
    return false;
}

bool UIElement::isPointInside(float px, float py) const {
    // Transform point to element's local space
    float localX = (px - x) / scaleX;
    float localY = (py - y) / scaleY;
    
    // Check if point is within bounds
    float left = -width * pivotX;
    float right = width * (1 - pivotX);
    float top = -height * pivotY;
    float bottom = height * (1 - pivotY);
    
    return (localX >= left && localX <= right && localY >= top && localY <= bottom);
}

void UIElement::setEnabled(bool enabled) {
    this->enabled = enabled;
    if (!enabled) {
        setHovered(false);
        setFocused(false);
        setPressed(false);
    }
}

void UIElement::setVisible(bool visible) {
    this->visible = visible;
}

void UIElement::setFocused(bool focused) {
    if (enabled) {
        this->focused = focused;
        if (focused) {
            triggerFocus();
        } else {
            triggerBlur();
        }
    }
}

void UIElement::setHovered(bool hovered) {
    if (enabled) {
        if (hovered && !this->hovered) {
            this->hovered = true;
            triggerHover();
        } else if (!hovered && this->hovered) {
            this->hovered = false;
            triggerUnhover();
        }
    }
}

void UIElement::setPressed(bool pressed) {
    if (enabled) {
        this->pressed = pressed;
        if (pressed) {
            triggerClick();
        }
    }
}

void UIElement::setPosition(float x, float y) {
    this->x = x;
    this->y = y;
}

void UIElement::setSize(float width, float height) {
    this->width = width;
    this->height = height;
}

void UIElement::setPivot(float pivotX, float pivotY) {
    this->pivotX = pivotX;
    this->pivotY = pivotY;
}

void UIElement::setBounds(float x, float y, float width, float height) {
    setPosition(x, y);
    setSize(width, height);
}

void UIElement::setColor(const SDL_Color& color) {
    this->color = color;
}

void UIElement::setHoverColor(const SDL_Color& color) {
    this->hoverColor = color;
}

void UIElement::setDisabledColor(const SDL_Color& color) {
    this->disabledColor = color;
}

void UIElement::setBorderColor(const SDL_Color& color) {
    this->borderColor = color;
}

void UIElement::setBackgroundColor(const SDL_Color& color) {
    this->backgroundColor = color;
}

void UIElement::setBorderWidth(float width) {
    this->borderWidth = width;
}

void UIElement::setCornerRadius(float radius) {
    this->cornerRadius = radius;
}

void UIElement::setAnimation(UIAnimationType type, float duration) {
    this->animationType = type;
    this->animationDuration = duration;
    animationTime = 0;
    animationActive = true;
}

void UIElement::startAnimation() {
    animationTime = 0;
    animationActive = true;
}

void UIElement::stopAnimation() {
    animationActive = false;
    animationTime = 0;
}

void UIElement::addChild(std::unique_ptr<UIElement> child) {
    if (child) {
        child->setParent(this);
        children.push_back(std::move(child));
    }
}

void UIElement::removeChild(const std::string& id) {
    auto it = std::find_if(children.begin(), children.end(),
        [&id](const std::unique_ptr<UIElement>& child) {
            return child->getId() == id;
        });
    
    if (it != children.end()) {
        children.erase(it);
    }
}

UIElement* UIElement::getChild(const std::string& id) const {
    auto it = std::find_if(children.begin(), children.end(),
        [&id](const std::unique_ptr<UIElement>& child) {
            return child->getId() == id;
        });
    
    return it != children.end() ? it->get() : nullptr;
}

void UIElement::setParent(UIElement* parent) {
    this->parent = parent;
}

void UIElement::bringToFront() {
    if (parent) {
        auto& siblings = parent->children;
        auto it = std::find_if(siblings.begin(), siblings.end(),
            [this](const std::unique_ptr<UIElement>& child) {
                return child.get() == this;
            });
        
        if (it != siblings.end()) {
            auto child = std::move(*it);
            siblings.erase(it);
            siblings.push_back(std::move(child));
        }
    }
}

void UIElement::sendToBack() {
    if (parent) {
        auto& siblings = parent->children;
        auto it = std::find_if(siblings.begin(), siblings.end(),
            [this](const std::unique_ptr<UIElement>& child) {
                return child.get() == this;
            });
        
        if (it != siblings.end()) {
            auto child = std::move(*it);
            siblings.erase(it);
            siblings.insert(siblings.begin(), std::move(child));
        }
    }
}

void UIElement::setZIndex(int zIndex) {
    this->zIndex = zIndex;
}

int UIElement::getZIndex() const {
    return zIndex;
}

void UIElement::move(float dx, float dy) {
    x += dx;
    y += dy;
    
    for (auto& child : children) {
        child->move(dx, dy);
    }
}

void UIElement::scale(float sx, float sy) {
    scaleX *= sx;
    scaleY *= sy;
    
    for (auto& child : children) {
        child->scale(sx, sy);
    }
}

void UIElement::rotate(float angle) {
    rotation += angle;
    
    for (auto& child : children) {
        child->rotate(angle);
    }
}

void UIElement::renderDebugInfo(SDL_Renderer* renderer) {
    // Draw bounding box
    SDL_Rect bounds = {
        static_cast<int>(x - width * pivotX),
        static_cast<int>(y - height * pivotY),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 100);
    SDL_RenderDrawRect(renderer, &bounds);
    
    // Draw pivot point
    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
    SDL_Rect pivot = {
        static_cast<int>(x - 2),
        static_cast<int>(y - 2),
        4,
        4
    };
    SDL_RenderFillRect(renderer, &pivot);
    
    // Draw children debug info
    for (auto& child : children) {
        child->renderDebugInfo(renderer);
    }
}

void UIElement::updateAnimation(float deltaTime) {
    if (animationActive) {
        animationTime += deltaTime;
        
        if (animationTime >= animationDuration) {
            animationTime = animationDuration;
            animationActive = false;
        }
        
        applyAnimationTransform();
    }
}

void UIElement::applyAnimationTransform() {
    float progress = animationTime / animationDuration;
    
    switch (animationType) {
        case UI_ANIM_FADE_IN:
            alpha = static_cast<Uint8>(255 * progress);
            break;
        case UI_ANIM_FADE_OUT:
            alpha = static_cast<Uint8>(255 * (1 - progress));
            break;
        case UI_ANIM_SCALE_IN:
            scaleX = scaleY = 1.0f + (1.0f - progress) * 0.5f;
            break;
        case UI_ANIM_SCALE_OUT:
            scaleX = scaleY = 1.0f * progress;
            break;
        case UI_ANIM_PULSE:
            scaleX = scaleY = 1.0f + sin(animationTime * 5) * 0.1f;
            break;
        default:
            break;
    }
}

void UIElement::triggerClick() {
    if (onClick) {
        onClick();
    }
}

void UIElement::triggerHover() {
    if (onHover) {
        onHover();
    }
}

void UIElement::triggerUnhover() {
    if (onUnhover) {
        onUnhover();
    }
}

void UIElement::triggerFocus() {
    if (onFocus) {
        onFocus();
    }
}

void UIElement::triggerBlur() {
    if (onBlur) {
        onBlur();
    }
}

void UIElement::triggerToggle(bool state) {
    if (onToggle) {
        onToggle(state);
    }
}

void UIElement::triggerValueChange(float value) {
    if (onValueChange) {
        onValueChange(value);
    }
}