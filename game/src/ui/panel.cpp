#include "panel.h"
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>

Panel::Panel(const std::string& id, const std::string& name, 
             float x, float y, float width, float height, 
             InputManager* inputManager)
    : UIElement(id, name, UI_ELEMENT_PANEL, inputManager),
      backgroundColor({10, 12, 15, 200}),    // Dark translucent background
      borderColor({0, 229, 255, 100}),      // Neon cyan border
      borderWidth(2.0f),
      cornerRadius(8.0f),
      gridEnabled(true),
      gridColor({0, 229, 255, 30}),         // Very subtle grid
      gridSize(32.0f),
      gridOpacity(0.3f),
      parallaxFactor(0.1f),
      parallaxOffset(0.0f)
{
    setBounds(x, y, width, height);
    setPivot(0.5f, 0.5f);
}

Panel::~Panel() {
    cleanup();
}

bool Panel::init() {
    return true;
}

void Panel::cleanup() {
    // Panel doesn't have specific cleanup needs
}

void Panel::update(float deltaTime) {
    UIElement::update(deltaTime);
    
    // Update parallax offset
    parallaxOffset += deltaTime * parallaxFactor * 10.0f;
}

void Panel::render(SDL_Renderer* renderer) {
    if (!visible) return;
    
    // Apply transformations
    applyAnimationTransform();
    
    // Render panel background
    renderBackground(renderer);
    
    // Render holographic grid effect
    if (gridEnabled) {
        renderGrid(renderer);
    }
    
    // Render parallax effect
    if (parallaxFactor > 0.0f) {
        renderParallaxEffect(renderer);
    }
    
    // Render border
    renderBorder(renderer);
    
    // Render children
    for (auto& child : children) {
        child->render(renderer);
    }
}

bool Panel::handleEvent(const SDL_Event& event) {
    // Handle events for children first
    for (auto& child : children) {
        if (child->handleEvent(event)) {
            return true;
        }
    }
    
    // Panel itself doesn't handle input by default
    return false;
}

bool Panel::isPointInside(float px, float py) const {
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

void Panel::setBackgroundColor(const SDL_Color& color) {
    backgroundColor = color;
}

void Panel::setBorderColor(const SDL_Color& color) {
    borderColor = color;
}

void Panel::setBorderWidth(float width) {
    borderWidth = width;
}

void Panel::setCornerRadius(float radius) {
    cornerRadius = radius;
}

void Panel::setGridEnabled(bool enabled) {
    gridEnabled = enabled;
}

void Panel::setGridColor(const SDL_Color& color) {
    gridColor = color;
}

void Panel::setGridSize(float size) {
    gridSize = size;
}

void Panel::setGridOpacity(float opacity) {
    gridOpacity = opacity;
}

void Panel::setParallaxFactor(float factor) {
    parallaxFactor = factor;
}

void Panel::renderBackground(SDL_Renderer* renderer) {
    SDL_Rect panelRect = {
        static_cast<int>(x - width * pivotX),
        static_cast<int>(y - height * pivotY),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    
    // Create a simple rounded rectangle effect
    SDL_SetRenderDrawColor(renderer, backgroundColor.r, backgroundColor.g, backgroundColor.b, backgroundColor.a);
    
    // Draw filled rectangle
    SDL_RenderFillRect(renderer, &panelRect);
}

void Panel::renderBorder(SDL_Renderer* renderer) {
    SDL_Rect panelRect = {
        static_cast<int>(x - width * pivotX),
        static_cast<int>(y - height * pivotY),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    
    // Draw border with glow effect
    SDL_SetRenderDrawColor(renderer, borderColor.r, borderColor.g, borderColor.b, borderColor.a);
    
    // Draw multiple border layers for glow effect
    for (int i = 0; i < 3; i++) {
        SDL_Rect borderRect = {
            panelRect.x - i,
            panelRect.y - i,
            panelRect.w + i * 2,
            panelRect.h + i * 2
        };
        
        Uint8 borderAlpha = borderColor.a / (i + 1);
        SDL_SetRenderDrawColor(renderer, borderColor.r, borderColor.g, borderColor.b, borderAlpha);
        SDL_RenderDrawRect(renderer, &borderRect);
    }
}

void Panel::renderGrid(SDL_Renderer* renderer) {
    SDL_Rect panelRect = {
        static_cast<int>(x - width * pivotX),
        static_cast<int>(y - height * pivotY),
        static_cast<int>(width),
        static_cast<int>(height)
    };
    
    // Calculate grid offset for parallax effect
    float gridOffsetX = parallaxOffset * parallaxFactor;
    float gridOffsetY = parallaxOffset * parallaxFactor * 0.5f;
    
    // Draw grid lines
    SDL_SetRenderDrawColor(renderer, gridColor.r, gridColor.g, gridColor.b, 
                          static_cast<Uint8>(gridColor.a * gridOpacity));
    
    // Vertical lines
    for (float gx = panelRect.x; gx < panelRect.x + panelRect.w; gx += gridSize) {
        float adjustedX = gx + gridOffsetX;
        SDL_RenderDrawLine(renderer, 
                          static_cast<int>(adjustedX), panelRect.y,
                          static_cast<int>(adjustedX), panelRect.y + panelRect.h);
    }
    
    // Horizontal lines
    for (float gy = panelRect.y; gy < panelRect.y + panelRect.h; gy += gridSize) {
        float adjustedY = gy + gridOffsetY;
        SDL_RenderDrawLine(renderer, 
                          panelRect.x, static_cast<int>(adjustedY),
                          panelRect.x + panelRect.w, static_cast<int>(adjustedY));
    }
}

void Panel::renderParallaxEffect(SDL_Renderer* renderer) {
    // Create a subtle parallax scrolling effect
    // This could be enhanced with actual texture scrolling in a more advanced implementation
    
    // Draw some moving dots for parallax effect
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 20); // Very subtle dots
    
    float dotSpacing = 100.0f;
    float dotSize = 2.0f;
    
    for (float dx = -dotSpacing; dx < width + dotSpacing; dx += dotSpacing) {
        for (float dy = -dotSpacing; dy < height + dotSpacing; dy += dotSpacing) {
            float dotX = x - width * pivotX + dx + (parallaxOffset * parallaxFactor * 0.5f);
            float dotY = y - height * pivotY + dy + (parallaxOffset * parallaxFactor * 0.3f);
            
            // Wrap around
            if (dotX < x - width * pivotX) dotX += width;
            if (dotX > x + width * (1 - pivotX)) dotX -= width;
            if (dotY < y - height * pivotY) dotY += height;
            if (dotY > y + height * (1 - pivotY)) dotY -= height;
            
            SDL_Rect dotRect = {
                static_cast<int>(dotX - dotSize / 2.0f),
                static_cast<int>(dotY - dotSize / 2.0f),
                static_cast<int>(dotSize),
                static_cast<int>(dotSize)
            };
            
            SDL_RenderFillRect(renderer, &dotRect);
        }
    }
}