#ifndef PANEL_H
#define PANEL_H

#include "uielement.h"
#include <vector>

class Panel : public UIElement {
private:
    // Panel styling
    SDL_Color backgroundColor;
    SDL_Color borderColor;
    float borderWidth;
    float cornerRadius;
    
    // Holographic grid effect
    bool gridEnabled;
    SDL_Color gridColor;
    float gridSize;
    float gridOpacity;
    
    // Parallax effect
    float parallaxFactor;
    float parallaxOffset;
    
public:
    Panel(const std::string& id, const std::string& name, 
          float x, float y, float width, float height, 
          InputManager* inputManager);
    
    virtual ~Panel();
    
    // Core methods
    virtual bool init() override;
    virtual void cleanup() override;
    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) override;
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event) override;
    virtual bool isPointInside(float px, float py) const override;
    
    // Panel-specific methods
    void setBackgroundColor(const SDL_Color& color);
    const SDL_Color& getBackgroundColor() const { return backgroundColor; }
    
    void setBorderColor(const SDL_Color& color);
    const SDL_Color& getBorderColor() const { return borderColor; }
    
    void setBorderWidth(float width);
    float getBorderWidth() const { return borderWidth; }
    
    void setCornerRadius(float radius);
    float getCornerRadius() const { return cornerRadius; }
    
    // Grid effects
    void setGridEnabled(bool enabled);
    void setGridColor(const SDL_Color& color);
    void setGridSize(float size);
    void setGridOpacity(float opacity);
    
    bool isGridEnabled() const { return gridEnabled; }
    const SDL_Color& getGridColor() const { return gridColor; }
    float getGridSize() const { return gridSize; }
    float getGridOpacity() const { return gridOpacity; }
    
    // Parallax effect
    void setParallaxFactor(float factor);
    float getParallaxFactor() const { return parallaxFactor; }
    
protected:
    void renderBackground(SDL_Renderer* renderer);
    void renderBorder(SDL_Renderer* renderer);
    void renderGrid(SDL_Renderer* renderer);
    void renderParallaxEffect(SDL_Renderer* renderer);
};

#endif // PANEL_H