#include "windowmanager.h"

#include <SDL2/SDL.h>

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

WindowManager::WindowManager()
    : window(nullptr),
      renderer(nullptr),
      dpiScale(1.0f),
      logicalDPI(96.0f),
      currentDPI(96.0f),
      lastFrameTime(0),
      frameTime(0.0f),
      m_fps(0.0f),
      targetFPS(60.0f),
      vsyncEnabled(true),
      presentInterval(1),
      currentDisplayIndex(0) {
    // Initialize default settings
    currentSettings.mode = WINDOW_MODE_WINDOWED;
    currentSettings.x = SDL_WINDOWPOS_CENTERED;
    currentSettings.y = SDL_WINDOWPOS_CENTERED;
    currentSettings.width = 1200;
    currentSettings.height = 800;
    currentSettings.resizable = true;
    currentSettings.borderless = false;
    currentSettings.fullscreen = false;
    currentSettings.maximized = false;
    currentSettings.minimized = false;
    currentSettings.visible = true;
    currentSettings.focused = true;
    currentSettings.mouseGrabbed = false;
    currentSettings.alwaysOnTop = false;
    currentSettings.allowHighDPI = true;
    currentSettings.brightness = 1.0f;
    currentSettings.gammaRamp = 1.0f;

    // Initialize previous settings
    previousSettings = currentSettings;

    // Initialize state flags
    m_isMinimized = false;
    m_isMaximized = false;
    m_isFocused = false;
    m_isMouseInWindow = false;
    m_isMouseRelative = false;

    // Scan displays
    scanDisplays();
}

WindowManager::~WindowManager() { cleanup(); }

bool WindowManager::init(const WindowSettings& settings) {
    // Save current settings as previous
    previousSettings = currentSettings;

    // Update current settings
    currentSettings = settings;

    // Validate window settings
    validateWindowSettings(currentSettings);

    // Initialize SDL video subsystem
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    // Calculate DPI scale
    calculateDPIScale();

    // Create window
    if (!createWindow(currentSettings)) {
        return false;
    }

    // Create renderer
    if (!createRenderer()) {
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }

    // Update window state
    updateWindowState();

    return true;
}

void WindowManager::cleanup() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }

    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }

    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool WindowManager::createWindow(const WindowSettings& settings) {
    Uint32 flags = 0;

    // Set basic flags
    if (settings.allowHighDPI) {
        flags |= SDL_WINDOW_ALLOW_HIGHDPI;
    }

    if (settings.resizable) {
        flags |= SDL_WINDOW_RESIZABLE;
    }

    if (settings.borderless) {
        flags |= SDL_WINDOW_BORDERLESS;
    }

    if (settings.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
    }

    if (settings.maximized) {
        flags |= SDL_WINDOW_MAXIMIZED;
    }

    if (settings.minimized) {
        flags |= SDL_WINDOW_MINIMIZED;
    }

    if (settings.alwaysOnTop) {
        flags |= SDL_WINDOW_ALWAYS_ON_TOP;
    }

    // Create window
    window = SDL_CreateWindow("Futures Countdown", settings.x, settings.y,
                              static_cast<int>(static_cast<float>(settings.width) * dpiScale),
                              static_cast<int>(static_cast<float>(settings.height) * dpiScale), flags);

    if (window == nullptr) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    return true;
}

bool WindowManager::createRenderer(int index, Uint32 flags) {
    // Set default flags if none provided
    if (flags == 0) {
        flags = SDL_RENDERER_ACCELERATED;

        if (vsyncEnabled) {
            flags |= SDL_RENDERER_PRESENTVSYNC;
        }
    }

    // Create renderer
    renderer = SDL_CreateRenderer(window, index, flags);

    if (renderer == nullptr) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    // Set logical size
    setRendererLogicalSize(currentSettings.width, currentSettings.height);

    // Set renderer scale for DPI awareness
    setRendererScale(dpiScale, dpiScale);

    return true;
}

void WindowManager::show() {
    if (window) {
        SDL_ShowWindow(window);
    }
}

void WindowManager::hide() {
    if (window) {
        SDL_HideWindow(window);
    }
}

void WindowManager::raise() {
    if (window) {
        SDL_RaiseWindow(window);
    }
}

void WindowManager::minimize() {
    if (window) {
        SDL_MinimizeWindow(window);
    }
}

void WindowManager::maximize() {
    if (window) {
        SDL_MaximizeWindow(window);
    }
}

void WindowManager::restore() {
    if (window) {
        SDL_RestoreWindow(window);
    }
}

void WindowManager::close() {
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}

bool WindowManager::isVisible() const {
    return window ? (SDL_GetWindowFlags(window) & SDL_WINDOW_SHOWN) != 0 : false;
}

void WindowManager::setTitle(const std::string& title) {
    if (window) {
        SDL_SetWindowTitle(window, title.c_str());
    }
}

void WindowManager::setIcon(SDL_Surface* icon) {
    if (window && icon) {
        SDL_SetWindowIcon(window, icon);
    }
}

void WindowManager::setBrightness(float brightness) {
    if (window) {
        SDL_SetWindowBrightness(window, brightness);
        currentSettings.brightness = brightness;
    }
}

void WindowManager::setGammaRamp(float gamma) {
    if (window) {
        Uint16 red[256], green[256], blue[256];

        SDL_CalculateGammaRamp(gamma, red);
        SDL_SetWindowGammaRamp(window, red, green, blue);
        currentSettings.gammaRamp = gamma;
    }
}

void WindowManager::setWindowMode(WindowMode mode) {
    if (!window) return;

    // Save current settings
    previousSettings = currentSettings;

    // Update mode
    currentSettings.mode = mode;

    // Apply mode-specific settings
    switch (mode) {
        case WINDOW_MODE_WINDOWED:
            switchToWindowed();
            break;

        case WINDOW_MODE_FULLSCREEN:
            switchToFullscreen();
            break;

        case WINDOW_MODE_MINI:
            switchToMiniWindow();
            break;

        case WINDOW_MODE_BORDERLESS:
            switchToBorderless();
            break;

        case WINDOW_MODE_MAXIMIZED:
            maximize();
            break;
    }
}

void WindowManager::setPosition(int x, int y) {
    if (window) {
        SDL_SetWindowPosition(window, x, y);
        currentSettings.x = x;
        currentSettings.y = y;
    }
}

void WindowManager::setSize(int width, int height) {
    if (window) {
        SDL_SetWindowSize(window, static_cast<int>(static_cast<float>(width) * dpiScale),
                          static_cast<int>(static_cast<float>(height) * dpiScale));
        currentSettings.width = width;
        currentSettings.height = height;

        // Update logical size
        setRendererLogicalSize(width, height);
    }
}

void WindowManager::setMinimumSize(int minWidth, int minHeight) {
    if (window) {
        SDL_SetWindowMinimumSize(window, static_cast<int>(static_cast<float>(minWidth) * dpiScale),
                                 static_cast<int>(static_cast<float>(minHeight) * dpiScale));
    }
}

void WindowManager::setMaximumSize(int maxWidth, int maxHeight) {
    if (window) {
        SDL_SetWindowMaximumSize(window, static_cast<int>(static_cast<float>(maxWidth) * dpiScale),
                                 static_cast<int>(static_cast<float>(maxHeight) * dpiScale));
    }
}

void WindowManager::setResizable(bool resizable) {
    if (window) {
        SDL_SetWindowResizable(window, resizable ? SDL_TRUE : SDL_FALSE);
        currentSettings.resizable = resizable;
    }
}

void WindowManager::setBorderless(bool borderless) {
    if (window) {
        SDL_SetWindowBordered(window, borderless ? SDL_FALSE : SDL_TRUE);
        currentSettings.borderless = borderless;
    }
}

int WindowManager::getX() const { return window ? currentSettings.x : 0; }

int WindowManager::getY() const { return window ? currentSettings.y : 0; }

int WindowManager::getWidth() const { return window ? currentSettings.width : 0; }

int WindowManager::getHeight() const { return window ? currentSettings.height : 0; }

int WindowManager::getMinimumWidth() const {
    return window ? 0 : 0;  // SDL_GetWindowMinimumWidth not available in all SDL versions
}

int WindowManager::getMinimumHeight() const {
    return window ? 0 : 0;  // SDL_GetWindowMinimumHeight not available in all SDL versions
}

int WindowManager::getMaximumWidth() const {
    return window ? 0 : 0;  // SDL_GetWindowMaximumWidth not available in all SDL versions
}

int WindowManager::getMaximumHeight() const {
    return window ? 0 : 0;  // SDL_GetWindowMaximumHeight not available in all SDL versions
}

void WindowManager::requestFocus() {
    if (window) {
        SDL_RaiseWindow(window);
        SDL_SetWindowInputFocus(window);
    }
}

void WindowManager::grabMouse(bool grab) {
    if (window) {
        SDL_SetWindowGrab(window, grab ? SDL_TRUE : SDL_FALSE);
        currentSettings.mouseGrabbed = grab;
    }
}

void WindowManager::setAlwaysOnTop(bool onTop) {
    if (window) {
        SDL_SetWindowAlwaysOnTop(window, onTop ? SDL_TRUE : SDL_FALSE);
        currentSettings.alwaysOnTop = onTop;
    }
}

void WindowManager::enterFullscreen() { setWindowMode(WINDOW_MODE_FULLSCREEN); }

void WindowManager::exitFullscreen() { setWindowMode(WINDOW_MODE_WINDOWED); }

void WindowManager::toggleFullscreen() {
    if (currentSettings.fullscreen) {
        exitFullscreen();
    } else {
        enterFullscreen();
    }
}

void WindowManager::enterMiniWindow() { setWindowMode(WINDOW_MODE_MINI); }

void WindowManager::exitMiniWindow() { setWindowMode(WINDOW_MODE_WINDOWED); }

void WindowManager::toggleMiniWindow() {
    if (currentSettings.mode == WINDOW_MODE_MINI) {
        exitMiniWindow();
    } else {
        enterMiniWindow();
    }
}

void WindowManager::enterBorderless() { setWindowMode(WINDOW_MODE_BORDERLESS); }

void WindowManager::exitBorderless() { setWindowMode(WINDOW_MODE_WINDOWED); }

void WindowManager::toggleBorderless() {
    if (currentSettings.borderless) {
        exitBorderless();
    } else {
        enterBorderless();
    }
}

void WindowManager::toggleMaximize() {
    if (m_isMaximized) {
        restore();
    } else {
        maximize();
    }
}

void WindowManager::toggleMinimize() {
    if (m_isMinimized) {
        restore();
    } else {
        minimize();
    }
}

void WindowManager::updateDPIScale() {
    calculateDPIScale();

    if (window) {
        // Update renderer scale
        setRendererScale(dpiScale, dpiScale);

        // Update window size
        setSize(currentSettings.width, currentSettings.height);
    }
}

void WindowManager::updateDisplayInfo() { scanDisplays(); }

DisplayInfo WindowManager::getCurrentDisplay() const {
    if (currentDisplayIndex >= 0 && currentDisplayIndex < static_cast<int>(displays.size())) {
        return displays[currentDisplayIndex];
    }
    return DisplayInfo();
}

void WindowManager::moveToDisplay(int displayIndex) {
    if (displayIndex < 0 || displayIndex >= static_cast<int>(displays.size())) {
        return;
    }

    currentDisplayIndex = displayIndex;
    (void)displayIndex; // Mark as unused

    // Move window to center of target display
    int x, y;
    WindowUtils::calculateCenteredPosition(currentSettings.width, currentSettings.height, x, y,
                                           displayIndex);

    setPosition(x, y);
}

void WindowManager::setRendererDrawColor(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    if (renderer) {
        SDL_SetRenderDrawColor(renderer, r, g, b, a);
    }
}

void WindowManager::setRendererLogicalSize(int width, int height) {
    if (renderer) {
        SDL_RenderSetLogicalSize(renderer, width, height);
    }
}

void WindowManager::setRendererScale(float scaleX, float scaleY) {
    if (renderer) {
        SDL_RenderSetScale(renderer, scaleX, scaleY);
    }
}

void WindowManager::setVSync(bool enabled) {
    vsyncEnabled = enabled;

    if (renderer) {
        // Recreate renderer with new VSync setting
        int flags = SDL_GetRendererInfo(renderer, nullptr);

        if (enabled) {
            flags |= SDL_RENDERER_PRESENTVSYNC;
            presentInterval = 1;
        } else {
            flags &= ~SDL_RENDERER_PRESENTVSYNC;
            presentInterval = 0;
        }

        SDL_DestroyRenderer(renderer);
        renderer = SDL_CreateRenderer(window, -1, flags);

        if (renderer) {
            setRendererLogicalSize(currentSettings.width, currentSettings.height);
            setRendererScale(dpiScale, dpiScale);
        }
    }
}

void WindowManager::setTargetFPS(float fps) { targetFPS = fps; }

void WindowManager::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_WINDOWEVENT:
            handleWindowEvent(event.window);
            break;

        case SDL_DISPLAYEVENT:
            handleDisplayEvent(event.display);
            break;

        case SDL_MOUSEMOTION:
            updateMouseState();
            break;

        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            updateMouseState();
            break;

        case SDL_KEYDOWN:
            if (event.key.keysym.sym == SDLK_F11) {
                toggleFullscreen();
            }
            break;
    }

    // Trigger event callbacks
    triggerEventCallback(event);
}

void WindowManager::addEventCallback(WindowEventCallback callback) {
    eventCallbacks.push_back(callback);
}

void WindowManager::removeEventCallback(WindowEventCallback callback) {
    // For std::function objects, we need to use a different approach
    // since they don't have a built-in equality operator
    
    // For now, just clear all callbacks (simplified approach)
    // In a real implementation, you would use a map with unique IDs
    (void)callback; // Mark as unused
    eventCallbacks.clear();
}

void WindowManager::saveSettings(const std::string& filename) {
    // Save current settings to file
    // This would typically use a JSON library or similar
    std::ofstream file(filename);
    if (file.is_open()) {
        file << "{\n";
        file << "  \"mode\": " << static_cast<int>(currentSettings.mode) << ",\n";
        file << "  \"x\": " << currentSettings.x << ",\n";
        file << "  \"y\": " << currentSettings.y << ",\n";
        file << "  \"width\": " << currentSettings.width << ",\n";
        file << "  \"height\": " << currentSettings.height << ",\n";
        file << "  \"resizable\": " << (currentSettings.resizable ? "true" : "false") << ",\n";
        file << "  \"borderless\": " << (currentSettings.borderless ? "true" : "false") << ",\n";
        file << "  \"fullscreen\": " << (currentSettings.fullscreen ? "true" : "false") << ",\n";
        file << "  \"vsync\": " << (vsyncEnabled ? "true" : "false") << ",\n";
        file << "  \"dpi_scale\": " << dpiScale << "\n";
        file << "}\n";
        file.close();
    }
}

void WindowManager::loadSettings(const std::string& filename) {
    // Load settings from file
    // This would typically use a JSON library or similar
    std::ifstream file(filename);
    if (file.is_open()) {
        // Simple parsing (in a real implementation, use a proper JSON parser)
        std::string line;
        while (std::getline(file, line)) {
            // Parse settings and update currentSettings
            // This is a simplified example
        }
        file.close();

        // Apply loaded settings
        applySettings();
    }
}

void WindowManager::printWindowInfo() const {
    if (!window) {
        printf("No window created\n");
        return;
    }

    printf("Window Info:\n");
    printf("  Position: (%d, %d)\n", getX(), getY());
    printf("  Size: %dx%d\n", getWidth(), getHeight());
    printf("  Mode: %s\n", WindowUtils::windowModeToString(currentSettings.mode).c_str());
    printf("  DPI Scale: %.2f\n", dpiScale);
    printf("  VSync: %s\n", vsyncEnabled ? "Enabled" : "Disabled");
    printf("  Flags: 0x%X\n", SDL_GetWindowFlags(window));
}

void WindowManager::printDisplayInfo() const {
    printf("Display Info:\n");
    printf("  Number of displays: %zu\n", displays.size());
    printf("  Current display: %d\n", currentDisplayIndex);

    for (size_t i = 0; i < displays.size(); ++i) {
        const DisplayInfo& display = displays[i];
        printf("  Display %zu: %s (%dx%d at %d,%d)\n", i, display.name.c_str(), display.width,
               display.height, display.x, display.y);
    }
}

void WindowManager::printRendererInfo() const {
    if (!renderer) {
        printf("No renderer created\n");
        return;
    }

    SDL_RendererInfo info;
    if (SDL_GetRendererInfo(renderer, &info) == 0) {
        printf("Renderer Info:\n");
        printf("  Name: %s\n", info.name);
        printf("  Flags: 0x%X\n", info.flags);
        printf("  Max Texture Width: %d\n", info.max_texture_width);
        printf("  Max Texture Height: %d\n", info.max_texture_height);
    }
}

void WindowManager::centerWindow() {
    if (!window) return;

    int x, y;
    WindowUtils::calculateCenteredPosition(currentSettings.width, currentSettings.height, x, y,
                                           currentDisplayIndex);

    setPosition(x, y);
}

void WindowManager::fitToDisplay(int displayIndex) {
    if (displayIndex < 0 || displayIndex >= static_cast<int>(displays.size())) {
        return;
    }

    const DisplayInfo& display = displays[displayIndex];

    // Set window size to fit display
    setSize(display.width, display.height);

    // Center window on display
    setPosition(display.x, display.y);
}

void WindowManager::maintainAspectRatio(float aspectRatio) {
    if (!window) return;

    int width, height;
    SDL_GetWindowSize(window, &width, &height);

    // Maintain aspect ratio
    WindowUtils::maintainAspectRatio(width, height, aspectRatio);

    setSize(width, height);
}

void WindowManager::constrainToDisplay(int displayIndex) {
    if (displayIndex < 0 || displayIndex >= static_cast<int>(displays.size())) {
        return;
    }

    const DisplayInfo& display = displays[displayIndex];

    // Get current window position and size
    int x = getX();
    int y = getY();
    int width = getWidth();
    int height = getHeight();

    // Constrain to display bounds
    if (x < display.x) x = display.x;
    if (y < display.y) y = display.y;
    if (x + width > display.x + display.width) {
        x = display.x + display.width - width;
    }
    if (y + height > display.y + display.height) {
        y = display.y + display.height - height;
    }

    setPosition(x, y);
}

void WindowManager::saveWindowState() {
    if (!window) return;

    // Save current window state
    SDL_GetWindowPosition(window, &currentSettings.x, &currentSettings.y);
    SDL_GetWindowSize(window, &currentSettings.width, &currentSettings.height);

    // Save other state flags
    Uint32 flags = SDL_GetWindowFlags(window);
    currentSettings.fullscreen = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    currentSettings.borderless = (flags & SDL_WINDOW_BORDERLESS) != 0;
    currentSettings.maximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
    currentSettings.minimized = (flags & SDL_WINDOW_MINIMIZED) != 0;
}

void WindowManager::restoreWindowState() {
    if (!window) return;

    // Restore window state
    setPosition(currentSettings.x, currentSettings.y);
    setSize(currentSettings.width, currentSettings.height);

    // Restore other state flags
    setResizable(currentSettings.resizable);
    setBorderless(currentSettings.borderless);
    setAlwaysOnTop(currentSettings.alwaysOnTop);

    if (currentSettings.maximized) {
        maximize();
    } else if (currentSettings.minimized) {
        minimize();
    } else {
        restore();
    }
}

void WindowManager::setWindowOpacity(float opacity) {
    if (window) {
        SDL_SetWindowOpacity(window, opacity);
    }
}

void WindowManager::setWindowShape(SDL_Surface* shape) {
    if (window && shape) {
        // SDL_SetWindowShape requires SDL_ttf or similar extension
        // For now, just ignore this call
    }
}

void WindowManager::showWindowMessageBox(const std::string& title, const std::string& message,
                                         Uint32 flags) {
    (void)flags; // Mark as unused
    SDL_MessageBoxData boxData;
    boxData.flags = SDL_MESSAGEBOX_INFORMATION; // Use a defined constant instead of the variable
    boxData.title = title.c_str();
    boxData.message = message.c_str();
    boxData.numbuttons = 0;
    boxData.buttons = nullptr;
    boxData.window = window;

    SDL_ShowMessageBox(&boxData, nullptr);
}

void WindowManager::updatePerformance() {
    // Calculate frame time
    Uint32 currentTime = SDL_GetTicks();
    if (lastFrameTime > 0) {
        frameTime = static_cast<float>(currentTime - lastFrameTime) / 1000.0f;
    }
    lastFrameTime = currentTime;

    // Calculate FPS
    updateFPS();
}

void WindowManager::capFrameRate() {
    if (targetFPS <= 0.0f) return;

    Uint32 frameTimeMs = static_cast<Uint32>(frameTime * 1000.0f);
    Uint32 targetFrameTimeMs = static_cast<Uint32>(1000.0f / targetFPS);

    if (frameTimeMs < targetFrameTimeMs) {
        SDL_Delay(targetFrameTimeMs - frameTimeMs);
    }
}

void WindowManager::handleWindowEvent(const SDL_WindowEvent& event) {
    switch (event.event) {
        case SDL_WINDOWEVENT_SHOWN:
            currentSettings.visible = true;
            break;

        case SDL_WINDOWEVENT_HIDDEN:
            currentSettings.visible = false;
            break;

        case SDL_WINDOWEVENT_EXPOSED:
            // Window needs to be redrawn
            break;

        case SDL_WINDOWEVENT_MOVED:
            currentSettings.x = event.data1;
            currentSettings.y = event.data2;
            break;

        case SDL_WINDOWEVENT_RESIZED:
            currentSettings.width = event.data1;
            currentSettings.height = event.data2;
            setRendererLogicalSize(event.data1, event.data2);
            break;

        case SDL_WINDOWEVENT_SIZE_CHANGED:
            // Size changed for some other reason
            break;

        case SDL_WINDOWEVENT_MINIMIZED:
            m_isMinimized = true;
            m_isMaximized = false;
            currentSettings.minimized = true;
            currentSettings.maximized = false;
            break;

        case SDL_WINDOWEVENT_MAXIMIZED:
            m_isMinimized = false;
            m_isMaximized = true;
            currentSettings.minimized = false;
            currentSettings.maximized = true;
            break;

        case SDL_WINDOWEVENT_RESTORED:
            m_isMinimized = false;
            m_isMaximized = false;
            currentSettings.minimized = false;
            currentSettings.maximized = false;
            break;

        case SDL_WINDOWEVENT_ENTER:
            m_isMouseInWindow = true;
            break;

        case SDL_WINDOWEVENT_LEAVE:
            m_isMouseInWindow = false;
            break;

        case SDL_WINDOWEVENT_FOCUS_GAINED:
            m_isFocused = true;
            currentSettings.focused = true;
            break;

        case SDL_WINDOWEVENT_FOCUS_LOST:
            m_isFocused = false;
            currentSettings.focused = false;
            break;

        case SDL_WINDOWEVENT_CLOSE:
            // Window should be closed
            break;

        case SDL_WINDOWEVENT_TAKE_FOCUS:
            // Window should take focus
            break;

        case SDL_WINDOWEVENT_HIT_TEST:
            // Window hit test
            break;

        case SDL_WINDOWEVENT_ICCPROF_CHANGED:
            // ICC profile changed
            break;

        case SDL_WINDOWEVENT_DISPLAY_CHANGED:
            // Display changed
            updateDisplayInfo();
            break;
    }
}

void WindowManager::handleDisplayEvent(const SDL_DisplayEvent& event) {
    switch (event.event) {
        case SDL_DISPLAYEVENT_ORIENTATION:
            // Display orientation changed
            break;

        case SDL_DISPLAYEVENT_CONNECTED:
            // Display connected
            scanDisplays();
            break;

        case SDL_DISPLAYEVENT_DISCONNECTED:
            // Display disconnected
            scanDisplays();
            break;

        case SDL_DISPLAYEVENT_MOVED:
            // Display moved
            scanDisplays();
            break;
    }
}

void WindowManager::switchToWindowed() {
    if (!window) return;

    // Remove fullscreen flags
    SDL_SetWindowFullscreen(window, 0);

    // Set borderless to false
    setBorderless(false);

    // Set maximized/minimized to false
    if (m_isMaximized) {
        restore();
    } else if (m_isMinimized) {
        restore();
    }

    // Update settings
    currentSettings.fullscreen = false;
    currentSettings.borderless = false;
    currentSettings.maximized = false;
    currentSettings.minimized = false;
}

void WindowManager::switchToFullscreen() {
    if (!window) return;

    // Set fullscreen
    SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);

    // Update settings
    currentSettings.fullscreen = true;
    currentSettings.borderless = false;
    currentSettings.maximized = false;
    currentSettings.minimized = false;
}

void WindowManager::switchToMiniWindow() {
    if (!window) return;

    // Remove fullscreen flags
    SDL_SetWindowFullscreen(window, 0);

    // Set borderless to false
    setBorderless(false);

    // Set maximized/minimized to false
    if (m_isMaximized) {
        restore();
    } else if (m_isMinimized) {
        restore();
    }

    // Set mini window size (640x360)
    setSize(640, 360);

    // Center window
    centerWindow();

    // Update settings
    currentSettings.fullscreen = false;
    currentSettings.borderless = false;
    currentSettings.maximized = false;
    currentSettings.minimized = false;
}

void WindowManager::switchToBorderless() {
    if (!window) return;

    // Remove fullscreen flags
    SDL_SetWindowFullscreen(window, 0);

    // Set borderless to true
    setBorderless(true);

    // Set maximized/minimized to false
    if (m_isMaximized) {
        restore();
    } else if (m_isMinimized) {
        restore();
    }

    // Update settings
    currentSettings.fullscreen = false;
    currentSettings.borderless = true;
    currentSettings.maximized = false;
    currentSettings.minimized = false;
}

void WindowManager::calculateDPIScale() {
    // Get DPI for current display
    currentDPI = getDisplayDPI(currentDisplayIndex);

    // Calculate DPI scale
    dpiScale = WindowUtils::calculateDPIScale(currentDPI);

    // Update logical DPI
    logicalDPI = currentDPI;
}

float WindowManager::getDisplayDPI(int displayIndex) {
    float ddpi, hdpi, vdpi;

    if (SDL_GetDisplayDPI(displayIndex, &ddpi, &hdpi, &vdpi) == 0) {
        return hdpi;  // Use horizontal DPI
    }

    return 96.0f;  // Default DPI
}

void WindowManager::scanDisplays() {
    displays.clear();

    int displayCount = SDL_GetNumVideoDisplays();
    for (int i = 0; i < displayCount; ++i) {
        DisplayInfo display;
        display.index = i;

        // Get display bounds
        SDL_Rect bounds;
        SDL_GetDisplayBounds(i, &bounds);
        display.x = bounds.x;
        display.y = bounds.y;
        display.width = bounds.w;
        display.height = bounds.h;

        // Get display name
        display.name = SDL_GetDisplayName(i);

        // Get display refresh rate
        SDL_DisplayMode mode;
        if (SDL_GetDesktopDisplayMode(i, &mode) == 0) {
            display.refreshRate = static_cast<float>(mode.refresh_rate);
        }

        // Get DPI
        display.dpi = getDisplayDPI(i);

        displays.push_back(display);
    }
}

DisplayInfo WindowManager::getDisplayInfo(int displayIndex) {
    if (displayIndex >= 0 && displayIndex < static_cast<int>(displays.size())) {
        return displays[displayIndex];
    }
    return DisplayInfo();
}

void WindowManager::validateWindowSettings(WindowSettings& settings) {
    // Ensure width and height are positive
    if (settings.width <= 0) settings.width = 800;
    if (settings.height <= 0) settings.height = 600;

    // Ensure position is valid
    if (settings.x < 0) settings.x = SDL_WINDOWPOS_CENTERED;
    if (settings.y < 0) settings.y = SDL_WINDOWPOS_CENTERED;

    // Ensure DPI scale is positive
    if (settings.brightness <= 0.0f) settings.brightness = 1.0f;
    if (settings.gammaRamp <= 0.0f) settings.gammaRamp = 1.0f;
}

void WindowManager::constrainWindowSettings(WindowSettings& settings) {
    // Constrain to current display
    if (currentDisplayIndex >= 0 && currentDisplayIndex < static_cast<int>(displays.size())) {
        const DisplayInfo& display = displays[currentDisplayIndex];

        // Constrain position
        if (settings.x < display.x) settings.x = display.x;
        if (settings.y < display.y) settings.y = display.y;

        // Constrain size
        if (settings.width > display.width) settings.width = display.width;
        if (settings.height > display.height) settings.height = display.height;
    }
}

void WindowManager::updateFPS() {
    // Simple FPS calculation
    static Uint32 lastTime = 0;
    static Uint32 frameCount = 0;
    static float fpsSum = 0.0f;

    Uint32 currentTime = SDL_GetTicks();
    frameCount++;

    if (currentTime - lastTime >= 1000) {
        m_fps = fpsSum / static_cast<float>(frameCount);
        fpsSum = 0.0f;
        frameCount = 0;
        lastTime = currentTime;
    }

    fpsSum += 1000.0f / static_cast<float>(currentTime - lastTime + 1);
}

void WindowManager::updateFrameTime() {
    // Update frame time
    Uint32 currentTime = SDL_GetTicks();
    if (lastFrameTime > 0) {
        frameTime = static_cast<float>(currentTime - lastFrameTime) / 1000.0f;
    }
    lastFrameTime = currentTime;
}

void WindowManager::triggerEventCallback(const SDL_Event& event) {
    for (const auto& callback : eventCallbacks) {
        callback(event);
    }
}

void WindowManager::updateWindowState() {
    if (!window) return;

    // Update window state flags
    Uint32 flags = SDL_GetWindowFlags(window);

    m_isMinimized = (flags & SDL_WINDOW_MINIMIZED) != 0;
    m_isMaximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
    m_isFocused = (flags & SDL_WINDOW_INPUT_FOCUS) != 0;
    m_isMouseInWindow = (flags & SDL_WINDOW_MOUSE_FOCUS) != 0;

    // Update window settings
    SDL_GetWindowPosition(window, &currentSettings.x, &currentSettings.y);
    SDL_GetWindowSize(window, &currentSettings.width, &currentSettings.height);

    currentSettings.fullscreen = (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    currentSettings.borderless = (flags & SDL_WINDOW_BORDERLESS) != 0;
    currentSettings.resizable = (flags & SDL_WINDOW_RESIZABLE) != 0;
    currentSettings.alwaysOnTop = (flags & SDL_WINDOW_ALWAYS_ON_TOP) != 0;
}

void WindowManager::updateMouseState() {
    if (!window) return;

    int x, y;
    Uint32 state = SDL_GetMouseState(&x, &y);
    (void)state; // Mark as unused

    // Check if mouse is in window
    int windowX, windowY, windowW, windowH;
    SDL_GetWindowPosition(window, &windowX, &windowY);
    SDL_GetWindowSize(window, &windowW, &windowH);

    m_isMouseInWindow =
        (x >= windowX && x < windowX + windowW && y >= windowY && y < windowY + windowH);
}

void WindowManager::updateRendererSettings() {
    if (!renderer) return;

    // Update renderer settings based on current window state
    setRendererLogicalSize(currentSettings.width, currentSettings.height);
    setRendererScale(dpiScale, dpiScale);
}

void WindowManager::createDefaultRenderer() {
    if (!window) return;

    // Create default renderer
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    if (renderer) {
        setRendererLogicalSize(currentSettings.width, currentSettings.height);
        setRendererScale(dpiScale, dpiScale);
    }
}

// WindowUtils namespace implementation
namespace WindowUtils {

std::string windowModeToString(WindowMode mode) {
    switch (mode) {
        case WINDOW_MODE_WINDOWED:
            return "Windowed";
        case WINDOW_MODE_FULLSCREEN:
            return "Fullscreen";
        case WINDOW_MODE_MINI:
            return "Mini";
        case WINDOW_MODE_BORDERLESS:
            return "Borderless";
        case WINDOW_MODE_MAXIMIZED:
            return "Maximized";
        default:
            return "Unknown";
    }
}

WindowMode stringToWindowMode(const std::string& mode) {
    if (mode == "Windowed") return WINDOW_MODE_WINDOWED;
    if (mode == "Fullscreen") return WINDOW_MODE_FULLSCREEN;
    if (mode == "Mini") return WINDOW_MODE_MINI;
    if (mode == "Borderless") return WINDOW_MODE_BORDERLESS;
    if (mode == "Maximized") return WINDOW_MODE_MAXIMIZED;
    return WINDOW_MODE_WINDOWED;  // Default
}

DisplayInfo getPrimaryDisplay() {
    DisplayInfo display;
    display.index = 0;

    SDL_Rect bounds;
    SDL_GetDisplayBounds(0, &bounds);
    display.x = bounds.x;
    display.y = bounds.y;
    display.width = bounds.w;
    display.height = bounds.h;
    display.name = SDL_GetDisplayName(0);

    SDL_DisplayMode mode;
    if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
        display.refreshRate = static_cast<float>(mode.refresh_rate);
    }

    display.dpi = 96.0f;  // Default

    return display;
}

DisplayInfo getDisplayAtPoint(int x, int y) {
    int displayCount = SDL_GetNumVideoDisplays();
    for (int i = 0; i < displayCount; ++i) {
        SDL_Rect bounds;
        SDL_GetDisplayBounds(i, &bounds);

        if (x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h) {
            DisplayInfo display;
            display.index = i;
            display.x = bounds.x;
            display.y = bounds.y;
            display.width = bounds.w;
            display.height = bounds.h;
            display.name = SDL_GetDisplayName(i);

            SDL_DisplayMode mode;
            if (SDL_GetDesktopDisplayMode(i, &mode) == 0) {
                display.refreshRate = static_cast<float>(mode.refresh_rate);
            }

            display.dpi = 96.0f;  // Default

            return display;
        }
    }

    return getPrimaryDisplay();  // Default to primary display
}

bool isPointInDisplay(int x, int y, int displayIndex) {
    if (displayIndex < 0 || displayIndex >= SDL_GetNumVideoDisplays()) {
        return false;
    }

    SDL_Rect bounds;
    SDL_GetDisplayBounds(displayIndex, &bounds);

    return (x >= bounds.x && x < bounds.x + bounds.w && y >= bounds.y && y < bounds.y + bounds.h);
}

void calculateCenteredPosition(int width, int height, int& x, int& y, int displayIndex) {
    if (displayIndex < 0 || displayIndex >= SDL_GetNumVideoDisplays()) {
        displayIndex = 0;
    }

    SDL_Rect bounds;
    SDL_GetDisplayBounds(displayIndex, &bounds);

    x = bounds.x + (bounds.w - width) / 2;
    y = bounds.y + (bounds.h - height) / 2;
}

void calculateConstrainedSize(int width, int height, int& constrainedWidth, int& constrainedHeight,
                              int displayIndex) {
    if (displayIndex < 0 || displayIndex >= SDL_GetNumVideoDisplays()) {
        displayIndex = 0;
    }

    SDL_Rect bounds;
    SDL_GetDisplayBounds(displayIndex, &bounds);

    constrainedWidth = std::min(width, bounds.w);
    constrainedHeight = std::min(height, bounds.h);
}

void maintainAspectRatio(int& width, int& height, float aspectRatio) {
    if (aspectRatio <= 0.0f) return;

    // Calculate new height based on width and aspect ratio
    int newHeight = static_cast<int>(static_cast<float>(width) / aspectRatio);

    // Or calculate new width based on height and aspect ratio
    int newWidth = static_cast<int>(static_cast<float>(height) * aspectRatio);

    // Choose the dimension that gives us the smaller area
    if (newHeight * width < height * newWidth) {
        height = newHeight;
    } else {
        width = newWidth;
    }
}

float calculateAspectRatio(int width, int height) {
    if (height <= 0) return 1.0f;
    return static_cast<float>(width) / static_cast<float>(height);
}

float calculateDPIScale(float dpi) {
    if (dpi <= 0.0f) return 1.0f;
    return dpi / 96.0f;  // 96 DPI is standard
}

float pointsToPixels(float points, float dpi) {
    return points * (dpi / 72.0f);  // 72 points per inch
}

float pixelsToPoints(float pixels, float dpi) { return pixels * (72.0f / dpi); }

SDL_Color hexToColor(const std::string& hex) {
    SDL_Color color = {0, 0, 0, 255};

    if (hex.length() >= 7) {
        // Parse #RRGGBB format
        std::string rStr = hex.substr(1, 2);
        std::string gStr = hex.substr(3, 2);
        std::string bStr = hex.substr(5, 2);

        color.r = static_cast<Uint8>(std::stoi(rStr, nullptr, 16));
        color.g = static_cast<Uint8>(std::stoi(gStr, nullptr, 16));
        color.b = static_cast<Uint8>(std::stoi(bStr, nullptr, 16));
    }

    return color;
}

std::string colorToHex(const SDL_Color& color) {
    std::stringstream ss;
    ss << "#" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(color.r)
       << static_cast<int>(color.g) << static_cast<int>(color.b);
    return ss.str();
}

void showInfoMessageBox(const std::string& title, const std::string& message) {
    SDL_MessageBoxData boxData;
    boxData.flags = SDL_MESSAGEBOX_INFORMATION;
    boxData.title = title.c_str();
    boxData.message = message.c_str();
    boxData.numbuttons = 1;
    SDL_MessageBoxButtonData button;
    button.buttonid = 0;
    button.text = "OK";
    button.flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
    boxData.buttons = &button;
    boxData.window = nullptr;

    SDL_ShowMessageBox(&boxData, nullptr);
}

void showWarningMessageBox(const std::string& title, const std::string& message) {
    SDL_MessageBoxData boxData;
    boxData.flags = SDL_MESSAGEBOX_WARNING;
    boxData.title = title.c_str();
    boxData.message = message.c_str();
    boxData.numbuttons = 1;
    SDL_MessageBoxButtonData button;
    button.buttonid = 0;
    button.text = "OK";
    button.flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
    boxData.buttons = &button;
    boxData.window = nullptr;

    SDL_ShowMessageBox(&boxData, nullptr);
}

void showErrorMessageBox(const std::string& title, const std::string& message) {
    SDL_MessageBoxData boxData;
    boxData.flags = SDL_MESSAGEBOX_ERROR;
    boxData.title = title.c_str();
    boxData.message = message.c_str();
    boxData.numbuttons = 1;
    SDL_MessageBoxButtonData button;
    button.buttonid = 0;
    button.text = "OK";
    button.flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;
    boxData.buttons = &button;
    boxData.window = nullptr;

    SDL_ShowMessageBox(&boxData, nullptr);
}

int showQuestionMessageBox(const std::string& title, const std::string& message) {
    SDL_MessageBoxData boxData;
    boxData.flags = SDL_MESSAGEBOX_INFORMATION; // Use a defined constant
    boxData.title = title.c_str();
    boxData.message = message.c_str();
    boxData.numbuttons = 2;

    SDL_MessageBoxButtonData buttons[2];
    buttons[0].buttonid = 0;
    buttons[0].text = "Yes";
    buttons[0].flags = SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT;

    buttons[1].buttonid = 1;
    buttons[1].text = "No";
    buttons[1].flags = 0;

    boxData.buttons = buttons;
    boxData.window = nullptr;

    int buttonId = -1;
    SDL_ShowMessageBox(&boxData, &buttonId);

    return buttonId;
}

std::string openFileDialog(const std::string& title, const std::string& defaultPath,
                           const std::string& filter) {
    (void)title; (void)defaultPath; (void)filter; // Mark as unused
    // This is a placeholder implementation
    // In a real implementation, you would use platform-specific file dialogs
    return "";
}

std::string saveFileDialog(const std::string& title, const std::string& defaultPath,
                           const std::string& filter) {
    (void)title; (void)defaultPath; (void)filter; // Mark as unused
    // This is a placeholder implementation
    // In a real implementation, you would use platform-specific file dialogs
    return "";
}

std::string selectFolderDialog(const std::string& title, const std::string& defaultPath) {
    (void)title; (void)defaultPath; // Mark as unused
    // This is a placeholder implementation
    // In a real implementation, you would use platform-specific file dialogs
    return "";
}

}  // namespace WindowUtils