#include "label.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <algorithm>
#include <cmath>

Label::Label(const std::string& id, const std::string& name, const std::string& text, 
             float x, float y, float width, float height, 
             InputManager* inputManager, TTF_Font* font)
    : UIElement(id, name, UI_ELEMENT_LABEL, inputManager),
      text(text), textTexture(nullptr), font(font),
      textColor({230, 247, 255, 255}),  // Light cyan
      shadowColor({0, 0, 0, 128}),      // Semi-transparent black
      shadowEnabled(true),
      shadowOffsetX(2),
      shadowOffsetY(2),
      floatOffset(0.0f),
      floatSpeed(1.0f),
      floatEnabled(false)
{
    setBounds(x, y, width, height);
    setPivot(0.5f, 0.5f);
    setBorderWidth(0.0f);
    setCornerRadius(0.0f);
}

Label::~Label() {
    cleanup();
}

bool Label::init() {
    updateTextTexture(nullptr);
    return true;
}

void Label::cleanup() {
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
        textTexture = nullptr;
    }
}

void Label::update(float deltaTime) {
    UIElement::update(deltaTime);
    
    // Update floating animation
    if (floatEnabled) {
        floatOffset = sin(SDL_GetTicks() * 0.001f * floatSpeed) * 5.0f;
    }
}

void Label::render(SDL_Renderer* renderer) {
    if (!visible) return;
    
    // Apply transformations
    applyAnimationTransform();
    
    // Render text with shadow
    renderTextWithShadow(renderer);
    
    // Render children
    for (auto& child : children) {
        child->render(renderer);
    }
}

bool Label::handleEvent(const SDL_Event& event) {
    // Labels don't handle input by default
    return false;
}

bool Label::isPointInside(float px, float py) const {
    // Labels don't have interactive area by default
    return false;
}

void Label::setText(const std::string& text) {
    if (this->text != text) {
        this->text = text;
        updateTextTexture(nullptr);
    }
}

void Label::setFont(TTF_Font* font) {
    if (this->font != font) {
        this->font = font;
        updateTextTexture(nullptr);
    }
}

void Label::setTextColor(const SDL_Color& color) {
    if (textColor.r != color.r || textColor.g != color.g || 
        textColor.b != color.b || textColor.a != color.a) {
        textColor = color;
        updateTextTexture(nullptr);
    }
}

void Label::setShadowEnabled(bool enabled) {
    shadowEnabled = enabled;
}

void Label::setShadowColor(const SDL_Color& color) {
    shadowColor = color;
}

void Label::setShadowOffset(int offsetX, int offsetY) {
    shadowOffsetX = offsetX;
    shadowOffsetY = offsetY;
}

void Label::setFloatingAnimation(bool enabled, float speed) {
    floatEnabled = enabled;
    floatSpeed = speed;
}

void Label::updateTextTexture(SDL_Renderer* renderer) {
    if (textTexture) {
        SDL_DestroyTexture(textTexture);
        textTexture = nullptr;
    }
    
    if (text.empty() || !font) return;
    
    SDL_Surface* surface = TTF_RenderText_Blended(font, text.c_str(), textColor);
    if (surface) {
        textTexture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }
}

void Label::renderTextWithShadow(SDL_Renderer* renderer) {
    if (!textTexture || text.empty()) return;
    
    int textW, textH;
    SDL_QueryTexture(textTexture, nullptr, nullptr, &textW, &textH);
    
    // Calculate position with floating animation
    float renderY = y + floatOffset;
    
    // Center text within label bounds
    SDL_Rect textRect = {
        static_cast<int>(x - textW / 2.0f),
        static_cast<int>(renderY - textH / 2.0f),
        textW,
        textH
    };
    
    // Render shadow first if enabled
    if (shadowEnabled) {
        SDL_Rect shadowRect = {
            textRect.x + shadowOffsetX,
            textRect.y + shadowOffsetY,
            textRect.w,
            textRect.h
        };
        
        // Create shadow texture
        SDL_Surface* shadowSurface = TTF_RenderText_Blended(font, text.c_str(), shadowColor);
        if (shadowSurface) {
            SDL_Texture* shadowTexture = SDL_CreateTextureFromSurface(renderer, shadowSurface);
            SDL_FreeSurface(shadowSurface);
            
            if (shadowTexture) {
                SDL_SetTextureAlphaMod(shadowTexture, shadowColor.a);
                SDL_RenderCopy(renderer, shadowTexture, nullptr, &shadowRect);
                SDL_DestroyTexture(shadowTexture);
            }
        }
    }
    
    // Render main text
    SDL_SetTextureColorMod(textTexture, textColor.r, textColor.g, textColor.b);
    SDL_SetTextureAlphaMod(textTexture, textColor.a);
    SDL_RenderCopy(renderer, textTexture, nullptr, &textRect);
}