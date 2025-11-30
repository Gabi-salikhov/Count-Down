#ifndef BUTTON_H
#define BUTTON_H

#include "uielement.h"
#include <functional>
#include <SDL2/SDL_ttf.h>

class Button : public UIElement {
private:
    std::string text;
    SDL_Texture* textTexture;
    TTF_Font* font;
    
    // Holographic effect properties
    float glowIntensity;
    float glowPulseSpeed;
    bool glowActive;
    
    // Button state colors
    SDL_Color normalColor;
    SDL_Color hoverColor;
    SDL_Color pressedColor;
    SDL_Color disabledColor;
    
public:
    Button(const std::string& id, const std::string& name, const std::string& text, 
           float x, float y, float width, float height, 
           InputManager* inputManager, TTF_Font* font = nullptr);
    
    virtual ~Button();
    
    // Core methods
    virtual bool init() override;
    virtual void cleanup() override;
    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) override;
    
    // Input handling
    virtual bool handleEvent(const SDL_Event& event) override;
    virtual bool isPointInside(float px, float py) const override;
    
    // Button-specific methods
    void setText(const std::string& text);
    const std::string& getText() const { return text; }
    
    void setFont(TTF_Font* font);
    TTF_Font* getFont() const { return font; }
    
    // Holographic effects
    void setGlowEffect(bool active, float intensity = 1.0f, float pulseSpeed = 2.0f);
    bool hasGlowEffect() const { return glowActive; }
    
    // Color schemes
    void setNormalColor(const SDL_Color& color);
    void setHoverColor(const SDL_Color& color);
    void setPressedColor(const SDL_Color& color);
    void setDisabledColor(const SDL_Color& color);
    
    const SDL_Color& getNormalColor() const { return normalColor; }
    const SDL_Color& getHoverColor() const { return hoverColor; }
    const SDL_Color& getPressedColor() const { return pressedColor; }
    const SDL_Color& getDisabledColor() const { return disabledColor; }
    
protected:
    void updateTextTexture(SDL_Renderer* renderer);
    void renderHolographicEffect(SDL_Renderer* renderer);
    void renderButtonBackground(SDL_Renderer* renderer);
    void renderButtonText(SDL_Renderer* renderer);
};

#endif // BUTTON_H