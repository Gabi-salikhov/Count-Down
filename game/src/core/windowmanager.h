#ifndef WINDOWMANAGER_H
#define WINDOWMANAGER_H

#include <SDL2/SDL.h>
#include <memory>
#include <string>
#include <functional>
#include <vector>

// Window modes
enum WindowMode {
    WINDOW_MODE_WINDOWED,
    WINDOW_MODE_FULLSCREEN,
    WINDOW_MODE_MINI,
    WINDOW_MODE_BORDERLESS,
    WINDOW_MODE_MAXIMIZED
};

// Display information
struct DisplayInfo {
    int index;
    int x, y;
    int width, height;
    float refreshRate;
    float dpi;
    std::string name;
    
    DisplayInfo() : index(0), x(0), y(0), width(0), height(0), refreshRate(0.0f), dpi(96.0f) {}
};

// Window settings
struct WindowSettings {
    WindowMode mode;
    int x, y;
    int width, height;
    bool resizable;
    bool borderless;
    bool fullscreen;
    bool maximized;
    bool minimized;
    bool visible;
    bool focused;
    bool mouseGrabbed;
    bool alwaysOnTop;
    bool allowHighDPI;
    float brightness;
    float gammaRamp;
    
    WindowSettings() : mode(WINDOW_MODE_WINDOWED), x(SDL_WINDOWPOS_CENTERED), y(SDL_WINDOWPOS_CENTERED),
                      width(1200), height(800), resizable(true), borderless(false), fullscreen(false),
                      maximized(false), minimized(false), visible(true), focused(true),
                      mouseGrabbed(false), alwaysOnTop(false), allowHighDPI(true),
                      brightness(1.0f), gammaRamp(1.0f) {}
};

// Window event callback function type
using WindowEventCallback = std::function<void(const SDL_Event& event)>;

class WindowManager {
private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    
    // Current window state
    WindowSettings currentSettings;
    WindowSettings previousSettings;
    
    // Display information
    std::vector<DisplayInfo> displays;
    int currentDisplayIndex;
    
    // DPI scaling
    float dpiScale;
    float logicalDPI;
    float currentDPI;
    
    // Window events
    std::vector<WindowEventCallback> eventCallbacks;
    
    // Window state tracking
    mutable bool m_isMinimized;
    mutable bool m_isMaximized;
    mutable bool m_isFocused;
    mutable bool m_isMouseInWindow;
    mutable bool m_isMouseRelative;
    
    // Performance tracking
    Uint32 lastFrameTime;
    float frameTime;
    float m_fps;
    float targetFPS;
    
    // VSync
    int presentInterval;
    bool vsyncEnabled;
    
public:
    // Constructor and destructor
    WindowManager();
    ~WindowManager();
    
    // Initialization
    bool init(const WindowSettings& settings);
    void cleanup();
    
    // Window creation
    bool createWindow(const WindowSettings& settings);
    bool createRenderer(int index = -1, Uint32 flags = SDL_RENDERER_ACCELERATED);
    
    // Window management
    void show();
    void hide();
    void raise();
    void minimize();
    void maximize();
    void restore();
    void close();
    
    // Window state
    bool isRunning() const { return window != nullptr; }
    bool isVisible() const;
    bool isMinimized() const { return m_isMinimized; }
    bool isMaximized() const { return m_isMaximized; }
    bool isFocused() const { return m_isFocused; }
    bool isMouseInWindow() const { return m_isMouseInWindow; }
    bool isMouseRelative() const { return m_isMouseRelative; }
    
    // Window properties
    void setTitle(const std::string& title);
    void setIcon(SDL_Surface* icon);
    void setBrightness(float brightness);
    void setGammaRamp(float gamma);
    
    // Window mode management
    void setWindowMode(WindowMode mode);
    WindowMode getWindowMode() const { return currentSettings.mode; }
    
    // Window size and position
    void setPosition(int x, int y);
    void setSize(int width, int height);
    void setMinimumSize(int minWidth, int minHeight);
    void setMaximumSize(int maxWidth, int maxHeight);
    void setResizable(bool resizable);
    void setBorderless(bool borderless);
    
    // Get window properties
    int getX() const;
    int getY() const;
    int getWidth() const;
    int getHeight() const;
    int getMinimumWidth() const;
    int getMinimumHeight() const;
    int getMaximumWidth() const;
    int getMaximumHeight() const;
    
    // Window focus and visibility
    void requestFocus();
    void grabMouse(bool grab);
    void setAlwaysOnTop(bool onTop);
    
    // Fullscreen management
    void enterFullscreen();
    void exitFullscreen();
    void toggleFullscreen();
    
    // Mini window management
    void enterMiniWindow();
    void exitMiniWindow();
    void toggleMiniWindow();
    
    // Borderless window management
    void enterBorderless();
    void exitBorderless();
    void toggleBorderless();
    
    // Maximize/Minimize
    void toggleMaximize();
    void toggleMinimize();
    
    // DPI scaling
    float getDPIScale() const { return dpiScale; }
    float getLogicalDPI() const { return logicalDPI; }
    float getCurrentDPI() const { return currentDPI; }
    void updateDPIScale();
    
    // Display management
    void updateDisplayInfo();
    const std::vector<DisplayInfo>& getDisplays() const { return displays; }
    DisplayInfo getCurrentDisplay() const;
    int getCurrentDisplayIndex() const { return currentDisplayIndex; }
    void moveToDisplay(int displayIndex);
    
    // Renderer management
    SDL_Renderer* getRenderer() const { return renderer; }
    void setRendererDrawColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255);
    void setRendererLogicalSize(int width, int height);
    void setRendererScale(float scaleX, float scaleY);
    
    // VSync management
    void setVSync(bool enabled);
    bool isVSyncEnabled() const { return vsyncEnabled; }
    
    // Performance management
    void setTargetFPS(float fps);
    float getTargetFPS() const { return targetFPS; }
    float getCurrentFPS() const { return m_fps; }
    float getFrameTime() const { return frameTime; }
    
    // Event handling
    void handleEvent(const SDL_Event& event);
    void addEventCallback(WindowEventCallback callback);
    void removeEventCallback(WindowEventCallback callback);
    
    // Window state queries
    bool isFullscreen() const { return currentSettings.fullscreen; }
    bool isBorderless() const { return currentSettings.borderless; }
    bool isResizable() const { return currentSettings.resizable; }
    bool isAlwaysOnTop() const { return currentSettings.alwaysOnTop; }
    
    // Window settings
    const WindowSettings& getCurrentSettings() const { return currentSettings; }
    const WindowSettings& getPreviousSettings() const { return previousSettings; }
    
    // Window state saving/loading
    void saveSettings(const std::string& filename);
    void loadSettings(const std::string& filename);
    
    // Window debugging
    void printWindowInfo() const;
    void printDisplayInfo() const;
    void printRendererInfo() const;
    
    // Window utilities
    void centerWindow();
    void fitToDisplay(int displayIndex = 0);
    void maintainAspectRatio(float aspectRatio);
    void constrainToDisplay(int displayIndex = 0);
    
    // Window state restoration
    void saveWindowState();
    void restoreWindowState();
    
    // Window effects
    void setWindowOpacity(float opacity);
    void setWindowShape(SDL_Surface* shape);
    void showWindowMessageBox(const std::string& title, const std::string& message, Uint32 flags = SDL_MESSAGEBOX_INFORMATION);
    
    // Performance monitoring
    void updatePerformance();
    void capFrameRate();
    
    // Window event types
    enum WindowEventType {
        WINDOW_EVENT_SHOWN,
        WINDOW_EVENT_HIDDEN,
        WINDOW_EVENT_EXPOSED,
        WINDOW_EVENT_MOVED,
        WINDOW_EVENT_RESIZED,
        WINDOW_EVENT_SIZE_CHANGED,
        WINDOW_EVENT_MINIMIZED,
        WINDOW_EVENT_MAXIMIZED,
        WINDOW_EVENT_RESTORED,
        WINDOW_EVENT_ENTER,
        WINDOW_EVENT_LEAVE,
        WINDOW_EVENT_FOCUS_GAINED,
        WINDOW_EVENT_FOCUS_LOST,
        WINDOW_EVENT_CLOSE,
        WINDOW_EVENT_TAKE_FOCUS,
        WINDOW_EVENT_HIT_TEST,
        WINDOW_EVENT_ICCPROF_CHANGED,
        WINDOW_EVENT_DISPLAY_CHANGED
    };
    
private:
    // Window event handling
    void handleWindowEvent(const SDL_WindowEvent& event);
    void handleDisplayEvent(const SDL_DisplayEvent& event);
    
    // Window mode switching
    void switchToWindowed();
    void switchToFullscreen();
    void switchToMiniWindow();
    void switchToBorderless();
    
    // DPI calculation
    void calculateDPIScale();
    float getDisplayDPI(int displayIndex);
    
    // Display management
    void scanDisplays();
    DisplayInfo getDisplayInfo(int displayIndex);
    
    // Window state validation
    void validateWindowSettings(WindowSettings& settings);
    void constrainWindowSettings(WindowSettings& settings);
    
    // Performance tracking
    void updateFPS();
    void updateFrameTime();
    
    // Event callback helpers
    void triggerEventCallback(const SDL_Event& event);
    
    // Window state helpers
    void updateWindowState();
    void updateMouseState();
    
    // Renderer helpers
    void updateRendererSettings();
    void createDefaultRenderer();
    
    // Settings helpers
    void applySettings();
};

// Window management utilities
namespace WindowUtils {
    // Window mode strings
    std::string windowModeToString(WindowMode mode);
    WindowMode stringToWindowMode(const std::string& mode);
    
    // Display utilities
    DisplayInfo getPrimaryDisplay();
    DisplayInfo getDisplayAtPoint(int x, int y);
    bool isPointInDisplay(int x, int y, int displayIndex);
    
    // Window size utilities
    void calculateCenteredPosition(int width, int height, int& x, int& y, int displayIndex = 0);
    void calculateConstrainedSize(int width, int height, int& constrainedWidth, int& constrainedHeight, int displayIndex = 0);
    
    // Aspect ratio utilities
    void maintainAspectRatio(int& width, int& height, float aspectRatio);
    float calculateAspectRatio(int width, int height);
    
    // DPI utilities
    float calculateDPIScale(float dpi);
    float pointsToPixels(float points, float dpi);
    float pixelsToPoints(float pixels, float dpi);
    
    // Color utilities
    SDL_Color hexToColor(const std::string& hex);
    std::string colorToHex(const SDL_Color& color);
    
    // Message box utilities
    void showInfoMessageBox(const std::string& title, const std::string& message);
    void showWarningMessageBox(const std::string& title, const std::string& message);
    void showErrorMessageBox(const std::string& title, const std::string& message);
    int showQuestionMessageBox(const std::string& title, const std::string& message);
    
    // File dialog utilities (platform specific)
    std::string openFileDialog(const std::string& title = "Open File", const std::string& defaultPath = "", const std::string& filter = "");
    std::string saveFileDialog(const std::string& title = "Save File", const std::string& defaultPath = "", const std::string& filter = "");
    std::string selectFolderDialog(const std::string& title = "Select Folder", const std::string& defaultPath = "");
}

#endif // WINDOWMANAGER_H