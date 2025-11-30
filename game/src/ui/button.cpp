#include "button.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>

Button::Button(const std::string& id, const std::string& name, const std::string& text, 
               float x, float y, float width, float height, 
               InputManager* inputManager, TTF_Font* font)
    : UIElement(id, name, UI_ELEMENT_BUTTON, inputManager),
      text(text), textTexture(nullptr), font(font),
      glowIntensity(0.0f), glowPulseSpeed(2.0f), glowActive(false),
      normalColor({0, 229, 255, 255}),      // Neon cyan
      hoverColor({255, 209, 102, 255}),     // Neon orange/yellow
      pressedColor({155, 107, 255, 255}),   // Purple
      disabledColor({100, 100, 100, 255})   // Gray
{
    setBounds(x, y, width, height);
    setPivot(0.5f, 0.5f);
    setBorderWidth(2.0f);
    setCornerRadius(8.0f);
}

Button::~Button() {
    cleanup();
}

bool Button::init() {
    updateTextTexture(nullptr);
    return true;
}

void Button::cleanup() {
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
        textTexture = nullptr;
    }
}

void Button::update(float deltaTime) {
    UIElement::update(deltaTime);
    
    // Update glow effect
    if (glowActive) {
        glowIntensity = 0.5f + 0.5f * sin(SDL_GetTicks() * 0.001f * glowPulseSpeed);
    }
}

void Button::render(SDL_Renderer* renderer) {
    if (!visible) return;
    
    // Apply transformations
    applyAnimationTransform();
    
    // Render button background with holographic effect
    renderButtonBackground(renderer);
    
    // Render holographic glow effect
    if (glowActive) {
        renderHolographicEffect(renderer);
    }
    
    // Render button text
    renderButtonText(renderer);
    
    // Render children
    for (auto& child : children) {
        child->render(renderer);
    }
}

bool Button::handleEvent(const SDL_Event& event) {
    if (!enabled || !visible) return false;
    
    // Handle events for children first
    for (auto& child : children) {
        if (child->handleEvent(event)) {
            return true;
        }
    }
    
    // Handle button-specific events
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

bool Button::isPointInside(float px, float py) const {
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

void Button::setText(const std::string& text) {
    if (this->text != text) {
        this->text = text;
        updateTextTexture(nullptr);
    }
}

void Button::setFont(TTF_Font* font) {
    if (this->font != font) {
        this->font = font;
        updateTextTexture(nullptr);
    }
}

void Button::setGlowEffect(bool active, float intensity, float pulseSpeed) {
    glowActive = active;
    glowIntensity = intensity;
    glowPulseSpeed = pulseSpeed;
}

void Button::setNormalColor(const SDL_Color& color) {
    normalColor = color;
}

void Button::setHoverColor(const SDL_Color& color) {
    hoverColor = color;
}

void Button::setPressedColor(const SDL_Color& color) {
    pressedColor = color;
}

void Button::setDisabledColor(const SDL_Color& color) {
    disabledColor = color;
}

void Button::updateTextTexture(SDL_Renderer* renderer) {
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
        textTexture = nullptr;
    }
    
    if (text.empty() || !font) return;
    
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), {255, 255, 255, 255});
    if (surface) {
        textTexture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }
}

void Button::renderHolographicEffect(SDL_Renderer* renderer) {
    if (!glowActive) return;
    
    // Create a temporary surface for the glow effect
    int w, h;
    SDL_QueryTexture(textTexture, nullptr, nullptr, &w, &h);
    
    // Render glow around the button
    SDL_Rect glowRect = {
        static_cast<int>(x - width * pivotX - 10),
        static_cast<int>(y - height * pivotY - 10),
        static_cast<int>(width + 20),
        static_cast<int>(height + 20)
    };
    
    // Create a pulsing glow effect
    Uint8 glowAlpha = static_cast<Uint8>(100 * glowIntensity);
    SDL_SetRenderDrawColor(renderer, 
                           normalColor.r, 
                           normalColor.g, 
                           normalColor.b, 
                           glowAlpha);
    
    // Draw multiple circles for glow effect
    for (int i = 3; i > 0; i--) {
        SDL_Rect glowLayer = {
            glowRect.x - i * 2,
            glowRect.y - i * 2,
            glowRect.w + i * 4,
            glowRect.h + i * 4
        };
        
        SDL_SetRenderDrawColor(renderer, 
                               normalColor.r, 
                               normalColor.g, 
                               normalColor.b, 
                               glowAlpha / (i + 1));
        
        // Draw rounded rectangle for glow
        for (int y = glowLayer.y; y < glowLayer.y + glowLayer.h; y++) {
            for (int x = glowLayer.x; x < glowLayer.x + glowLayer.w; x++) {
                // Check if point is within rounded rectangle
                float dx = x - (glowLayer.x + glowLayer.w / 2.0f);
                float dy = y - (glowLayer.y + glowLayer.h / 2.0f);
                float distance = sqrt(dx * dx + dy * dy);
                
                if (distance < (glowLayer.w / 2.0f)) {
                    SDL_RenderDrawPoint(renderer, x, y);
                }
            }
        }
    }
}

void Button::renderButtonBackground(SDL_Renderer* renderer) {
    // Determine button color based on state
    SDL_Color currentColor;
    if (!enabled) {
        currentColor = disabledColor;
    } else if (pressed) {
        currentColor = pressedColor;
    } else if (hovered) {
        currentColor = hoverColor;
    } else {
        currentColor = normalColor;
    }
    
    // Draw button background with rounded corners
    SDL_Rect buttonRect = {
        static_cast<int>(x - width * pivotX),
        static_cast<int>(y - height * pivotY),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    
    // Create a simple rounded rectangle effect
    SDL_SetRenderDrawColor(renderer, currentColor.r, currentColor.g, currentColor.b, currentColor.a);
    
    // Draw filled rectangle
    SDL_RenderFillRect(renderer, &buttonRect);
    
    // Draw border
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, currentColor.a);
    SDL_RenderDrawRect(renderer, &buttonRect);
    
    // Draw inner glow effect
    if (enabled && (hovered || pressed)) {
        SDL_Rect innerRect = {
            buttonRect.x + 2,
            buttonRect.y + 2,
            buttonRect.w - 4,
            buttonRect.h - 4
        };
        
        Uint8 innerAlpha = hovered ? 100 : 50;
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, innerAlpha);
        SDL_RenderDrawRect(renderer, &innerRect);
    }
}

void Button::renderButtonText(SDL_Renderer* renderer) {
    if (!textTexture || text.empty()) return;
    
    int textW, textH;
    SDL_QueryTexture(textTexture, nullptr, nullptr, &textW, &textH);
    
    // Center text within button
    SDL_Rect textRect = {
        static_cast<int>(x - textW / 2.0f),
        static_cast<int>(y - textH / 2.0f),
        textW,
        textH
    };
    
    // Set text color based on button state
    SDL_Color textColor = {255, 255, 255, 255}; // White text
    if (!enabled) {
        textColor = {150, 150, 150, 255}; // Gray text when disabled
    }
    
    // Modulate texture color
    SDL_SetTextureColorMod(textTexture, textColor.r, textColor.g, textColor.b);
    SDL_SetTextureAlphaMod(textTexture, textColor.a);
    
    // Render text
    SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
}