#include "uimanager.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include <algorithm>

UIManager::UIManager(SDL_Renderer* rendererPtr, ResourceManager* resourceManagerPtr,
                     InputManager* inputManagerPtr)
    : renderer(rendererPtr),
      resourceManager(resourceManagerPtr),
      inputManager(inputManagerPtr),
      focusedElement(nullptr),
      hoveredElement(nullptr),
      pressedElement(nullptr) {}

UIManager::~UIManager() { cleanup(); }

bool UIManager::init() { return true; }

void UIManager::cleanup() {
    clearElements();
    focusedElement = nullptr;
    hoveredElement = nullptr;
    pressedElement = nullptr;
    activeAnimations.clear();
}

UIElement* UIManager::createElement(const std::string& id, const std::string& name,
                                    UIElementType type) {
    (void)id; (void)name; (void)type; // Mark as used to avoid unused parameter warnings
    // This would need to be implemented based on the type
    // For now, return nullptr
    return nullptr;
}

UIElement* UIManager::getElement(const std::string& id) const {
    auto it = elementMap.find(id);
    return (it != elementMap.end()) ? it->second : nullptr;
}

void UIManager::removeElement(const std::string& id) {
    auto it = elementMap.find(id);
    if (it != elementMap.end()) {
        UIElement* element = it->second;

        // Remove from root elements if it's a root element
        for (auto& root : rootElements) {
            if (root.get() == element) {
                rootElements.erase(
                    std::remove(rootElements.begin(), rootElements.end(), std::move(root)),
                    rootElements.end());
                break;
            }
        }

        // Clean up the element
        cleanupElement(element);

        // Remove from map
        elementMap.erase(it);
    }
}

void UIManager::clearElements() {
    rootElements.clear();
    elementMap.clear();
    focusedElement = nullptr;
    hoveredElement = nullptr;
    pressedElement = nullptr;
}

void UIManager::addRootElement(std::unique_ptr<UIElement> element) {
    if (element) {
        registerElement(element.get());
        rootElements.push_back(std::move(element));
    }
}

void UIManager::removeRootElement(const std::string& id) { removeElement(id); }

UIElement* UIManager::getRootElement(const std::string& id) const { return getElement(id); }

void UIManager::setFocusedElement(UIElement* element) {
    if (focusedElement != element) {
        if (focusedElement) {
            focusedElement->setFocused(false);
        }

        focusedElement = element;

        if (focusedElement) {
            focusedElement->setFocused(true);
        }
    }
}

void UIManager::setHoveredElement(UIElement* element) {
    if (hoveredElement != element) {
        if (hoveredElement) {
            hoveredElement->setHovered(false);
        }

        hoveredElement = element;

        if (hoveredElement) {
            hoveredElement->setHovered(true);
        }
    }
}

void UIManager::setPressedElement(UIElement* element) { pressedElement = element; }

void UIManager::update(float deltaTime) {
    // Update animations
    updateAnimations(deltaTime);

    // Update all root elements
    for (auto& element : rootElements) {
        if (element->isVisible()) {
            element->update(deltaTime);
        }
    }
}

void UIManager::render() {
    if (!renderer) return;

    // Render all root elements
    for (auto& element : rootElements) {
        if (element->isVisible()) {
            element->render(renderer);
        }
    }
}

bool UIManager::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_MOUSEMOTION:
            handleMouseMotion(event.motion);
            break;

        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            handleMouseButton(event.button);
            break;

        case SDL_KEYDOWN:
        case SDL_KEYUP:
            handleKeyboard(event.key);
            break;

        case SDL_TEXTINPUT:
            handleTextInput(event.text);
            break;
    }

    return false;
}

void UIManager::setTheme(const UITheme& newTheme) {
    (void)newTheme; // Mark as used to avoid unused parameter warning
    this->theme = newTheme;

    // Apply theme to all elements
    for (auto& element : rootElements) {
        applyThemeToElement(element.get());
    }
}

void UIManager::startAnimation(UIElement* element, UIAnimationType type, float duration) {
    if (element) {
        activeAnimations.emplace_back(element, type, static_cast<float>(SDL_GetTicks()) / 1000.0f, duration);
    }
}

void UIManager::stopAnimation(UIElement* element) {
    if (element) {
        activeAnimations.erase(
            std::remove_if(activeAnimations.begin(), activeAnimations.end(),
                           [element](const UIAnimation& anim) { return anim.element == element; }),
            activeAnimations.end());
    }
}

void UIManager::updateAnimations(float deltaTime) {
    (void)deltaTime; // Mark as used to avoid unused parameter warnings
    for (auto& anim : activeAnimations) {
        if (anim.active) {
            float currentTime = static_cast<float>(SDL_GetTicks()) / 1000.0f;
            float elapsed = currentTime - anim.startTime;

            if (elapsed >= anim.duration) {
                anim.active = false;
                // Apply final state
                switch (anim.type) {
                    case UI_ANIM_FADE_OUT:
                        anim.element->setVisible(false);
                        break;
                    case UI_ANIM_SCALE_OUT:
                        // Scale to 0
                        break;
                    default:
                        break;
                }
            } else {
                // Apply animation based on type
                // float progress = elapsed / anim.duration; // Mark as used to avoid unused variable warning

                switch (anim.type) {
                    case UI_ANIM_FADE_IN:
                    case UI_ANIM_FADE_OUT: {
                        // float alpha = (anim.type == UI_ANIM_FADE_IN) ? progress : (1.0f - progress); // Mark as used to avoid unused variable warning
                        // Apply alpha to element
                        break;
                    }
                    case UI_ANIM_SCALE_IN:
                    case UI_ANIM_SCALE_OUT: {
                        // float scale = // Mark as used to avoid unused variable warning
                            // (anim.type == UI_ANIM_SCALE_IN) ? progress : (1.0f - progress); // Mark as used to avoid unused-value warning
                        // Apply scale to element
                        break;
                    }
                    default:
                        break;
                }
            }
        }
    }

    // Remove inactive animations
    activeAnimations.erase(std::remove_if(activeAnimations.begin(), activeAnimations.end(),
                                          [](const UIAnimation& anim) { return !anim.active; }),
                           activeAnimations.end());
}

std::unique_ptr<UIButton> UIManager::createButton(const std::string& id, const std::string& text,
                                                  float x, float y, float width, float height) {
    auto button = std::make_unique<UIButton>(id, "Button", inputManager);
    button->init();
    button->setText(text);
    button->setBounds(x, y, width, height);
    button->setColor(theme.primaryColor);
    button->setHoverColor(theme.secondaryColor);
    button->setBorderColor(theme.borderColor);
    button->setBorderWidth(theme.defaultBorderWidth);
    button->setCornerRadius(theme.defaultCornerRadius);
    button->setTextColor(theme.textColor);
    button->setHoverTextColor(theme.textColor);

    return button;
}

std::unique_ptr<UILabel> UIManager::createLabel(const std::string& id, const std::string& text,
                                                float x, float y, TTF_Font* font) {
    auto label = std::make_unique<UILabel>(id, "Label", inputManager);
    label->init();
    label->setText(text);
    label->setPosition(x, y);
    label->setColor(theme.textColor);
    label->setFont(font ? font : theme.defaultFont);

    return label;
}

std::unique_ptr<UIPanel> UIManager::createPanel(const std::string& id, float x, float y,
                                                float width, float height) {
    auto panel = std::make_unique<UIPanel>(id, "Panel", inputManager);
    panel->init();
    panel->setBounds(x, y, width, height);
    panel->setColor(theme.backgroundColor);
    panel->setBorderColor(theme.borderColor);
    panel->setBorderWidth(theme.defaultBorderWidth);
    panel->setCornerRadius(theme.defaultCornerRadius);

    return panel;
}

void UIManager::centerElement(UIElement* element) {
    if (element && renderer) {
        int w, h;
        SDL_GetRendererOutputSize(renderer, &w, &h);

        float elementW = element->getWidth();
        float elementH = element->getHeight();

        element->setPosition(static_cast<float>(static_cast<int>(w) - static_cast<int>(elementW)) / 2, static_cast<float>(static_cast<int>(h) - static_cast<int>(elementH)) / 2);
    }
}

void UIManager::alignElement(UIElement* element, UIAlignment alignment, float offsetX,
                             float offsetY) {
    if (element && renderer) {
        int w, h;
        SDL_GetRendererOutputSize(renderer, &w, &h);

        float x = element->getX();
        float y = element->getY();
        float elementW = element->getWidth();
        float elementH = element->getHeight();

        switch (alignment) {
            case UI_ALIGN_LEFT:
                x = offsetX;
                break;
            case UI_ALIGN_CENTER:
                x = static_cast<float>(static_cast<int>(w) - static_cast<int>(elementW)) / 2 + offsetX;
                break;
            case UI_ALIGN_RIGHT:
                x = static_cast<float>(static_cast<int>(w) - static_cast<int>(elementW)) + offsetX;
                break;
            case UI_ALIGN_TOP:
                y = offsetY;
                break;
            case UI_ALIGN_BOTTOM:
                y = static_cast<float>(static_cast<int>(h) - static_cast<int>(elementH)) + offsetY;
                break;
            case UI_ALIGN_TOP_LEFT:
                x = offsetX;
                y = offsetY;
                break;
            case UI_ALIGN_TOP_RIGHT:
                x = static_cast<float>(static_cast<int>(w) - static_cast<int>(elementW)) + offsetX;
                y = offsetY;
                break;
            case UI_ALIGN_BOTTOM_LEFT:
                x = offsetX;
                y = static_cast<float>(static_cast<int>(h) - static_cast<int>(elementH)) + offsetY;
                break;
            case UI_ALIGN_BOTTOM_RIGHT:
                x = static_cast<float>(static_cast<int>(w) - static_cast<int>(elementW)) + offsetX;
                y = static_cast<float>(static_cast<int>(h) - static_cast<int>(elementH)) + offsetY;
                break;
        }

        element->setPosition(x, y);
    }
}

void UIManager::arrangeElementsHorizontally(std::vector<UIElement*>& elements, float startX,
                                            float startY, float spacing) {
    float currentX = startX;

    for (auto* element : elements) {
        if (element) {
            element->setPosition(currentX, startY);
            currentX += element->getWidth() + spacing;
        }
    }
}

void UIManager::arrangeElementsVertically(std::vector<UIElement*>& elements, float startX,
                                          float startY, float spacing) {
    float currentY = startY;

    for (auto* element : elements) {
        if (element) {
            element->setPosition(startX, currentY);
            currentY += element->getHeight() + spacing;
        }
    }
}

void UIManager::renderDebugInfo() {
    // Render debug information
    if (renderer) {
        // Render element count
        // SDL_Color debugColor = {255, 255, 255, 255}; // Mark as used to avoid unused variable warning
        // This would need a font to render text
        // For now, just log to console
        printf("UI Debug: %zu elements, %zu root elements\n", elementMap.size(),
               rootElements.size());
    }
}

void UIManager::printElementTree() {
    printf("UI Element Tree:\n");
    for (const auto& element : rootElements) {
        (void)element; // Mark as used to avoid unused variable warning
        // printElementRecursive(element.get(), 0); // This function doesn't exist yet
    }
}

void UIManager::printElementRecursive(UIElement* element, int depth) {
    if (element) {
        std::string indent(depth * 2, ' ');
        printf("%s- Element (ID: %s)\n", indent.c_str(), element->id.c_str());
        
        // Print children would require access to protected members
        // For now, just print the element itself
    }
}

void UIManager::updateElementZIndices() {
    // Update z-indices based on order in rootElements
    for (size_t i = 0; i < rootElements.size(); ++i) {
        rootElements[i]->setZIndex(static_cast<int>(i));
    }
}

void UIManager::sortElementsByZIndex() {
    std::sort(rootElements.begin(), rootElements.end(),
              [](const std::unique_ptr<UIElement>& a, const std::unique_ptr<UIElement>& b) {
                  return a->getZIndex() < b->getZIndex();
              });
}

void UIManager::cleanupElement(UIElement* element) {
    if (element) {
        // Remove from focus/hover/pressed if it's currently focused
        if (focusedElement == element) {
            focusedElement = nullptr;
        }
        if (hoveredElement == element) {
            hoveredElement = nullptr;
        }
        if (pressedElement == element) {
            pressedElement = nullptr;
        }

        // Stop animations
        stopAnimation(element);

        // Clean up the element
        element->cleanup();
    }
}

void UIManager::registerElement(UIElement* element) {
    if (element) {
        elementMap[element->id] = element;
    }
}

void UIManager::unregisterElement(UIElement* element) {
    if (element) {
        elementMap.erase(element->id);
    }
}

void UIManager::applyThemeToElement(UIElement* element) {
    if (element) {
        // Apply theme colors and properties
        // This would be implemented based on element type
    }
}

void UIManager::handleMouseMotion(const SDL_MouseMotionEvent& event) {
    // Find element under mouse
    UIElement* element = getElementAtPosition(static_cast<float>(event.x), static_cast<float>(event.y));

    if (element != hoveredElement) {
        if (hoveredElement) {
            hoveredElement->setHovered(false);
            if (hoveredElement->onUnhover) {
                hoveredElement->onUnhover();
            }
        }

        hoveredElement = element;

        if (hoveredElement) {
            hoveredElement->setHovered(true);
            if (hoveredElement->onHover) {
                hoveredElement->onHover();
            }
        }
    }

    // Send motion event to hovered element
    if (hoveredElement) {
        SDL_Event hoverEvent;
        hoverEvent.type = SDL_MOUSEMOTION;
        hoverEvent.motion = event;
        hoveredElement->handleEvent(hoverEvent);
    }
}

void UIManager::handleMouseButton(const SDL_MouseButtonEvent& event) {
    UIElement* element = getElementAtPosition(static_cast<float>(event.x), static_cast<float>(event.y));

    if (event.type == SDL_MOUSEBUTTONDOWN) {
        pressedElement = element;

        if (element) {
            element->setPressed(true);

            if (event.button == SDL_BUTTON_LEFT) {
                setFocusedElement(element);

                if (element->onClick) {
                    element->onClick();
                }
            }
        }
    } else if (event.type == SDL_MOUSEBUTTONUP) {
        if (pressedElement) {
            pressedElement->setPressed(false);

            if (pressedElement == element && event.button == SDL_BUTTON_LEFT) {
                // Handle click if still over the same element
            }
        }

        pressedElement = nullptr;
    }
}

void UIManager::handleKeyboard(const SDL_KeyboardEvent& event) {
    if (focusedElement) {
        SDL_Event keyEvent;
        keyEvent.type = event.type;
        keyEvent.key = event;
        focusedElement->handleEvent(keyEvent);
    }
}

void UIManager::handleTextInput(const SDL_TextInputEvent& event) {
    if (focusedElement) {
        SDL_Event textEvent;
        textEvent.type = SDL_TEXTINPUT;
        textEvent.text = event;
        focusedElement->handleEvent(textEvent);
    }
}

UIElement* UIManager::getElementAtPosition(float x, float y) {
    // Check elements in reverse order (top to bottom)
    for (auto it = rootElements.rbegin(); it != rootElements.rend(); ++it) {
        UIElement* element = it->get();

        if (element->isVisible() && element->isEnabled()) {
            if (element->isPointInside(static_cast<float>(x), static_cast<float>(y))) {
                return element;
            }
        }
    }

    return nullptr;
}