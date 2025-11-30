#ifndef LABEL_H
#define LABEL_H

#include "uielement.h"
#include <SDL2/SDL_ttf.h>

class Label : public UIElement {
private:
    std::string text;
    SDL_Texture* textTexture;
    TTF_Font* font;
    SDL_Color textColor;
    SDL_Color shadowColor;
    bool shadowEnabled;
    int shadowOffsetX;
    int shadowOffsetY;
    
    // Animation properties
    float floatOffset;
    float floatSpeed;
    bool floatEnabled;
    
public:
    Label(const std::string& id, const std::string& name, const std::string& text, 
          float x, float y, float width, float height, 
          InputManager* inputManager, TTF_Font* font = nullptr);
    
    virtual ~Label();
    
    // Core methods
    virtual bool init() override;
    virtual void cleanup() override;
    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) override;
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event) override;
    virtual bool isPointInside(float px, float py) const override;
    
    // Label-specific methods
    void setText(const std::string& text);
    const std::string& getText() const { return text; }
    
    void setFont(TTF_Font* font);
    TTF_Font* getFont() const { return font; }
    
    void setTextColor(const SDL_Color& color);
    const SDL_Color& getTextColor() const { return textColor; }
    
    // Shadow effects
    void setShadowEnabled(bool enabled);
    void setShadowColor(const SDL_Color& color);
    void setShadowOffset(int offsetX, int offsetY);
    
    bool isShadowEnabled() const { return shadowEnabled; }
    const SDL_Color& getShadowColor() const { return shadowColor; }
    int getShadowOffsetX() const { return shadowOffsetX; }
    int getShadowOffsetY() const { return shadowOffsetY; }
    
    // Floating animation
    void setFloatingAnimation(bool enabled, float speed = 1.0f);
    bool isFloatingAnimationEnabled() const { return floatEnabled; }
    float getFloatingSpeed() const { return floatSpeed; }
    
protected:
    void updateTextTexture(SDL_Renderer* renderer);
    void renderTextWithShadow(SDL_Renderer* renderer);
};

#endif // LABEL_H