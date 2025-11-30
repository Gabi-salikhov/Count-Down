#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_gamecontroller.h>
#include <unordered_map>
#include <vector>
#include <functional>
#include <memory>
#include <string>

// Input action types
enum InputAction {
    INPUT_ACTION_MOVE_LEFT,
    INPUT_ACTION_MOVE_RIGHT,
    INPUT_ACTION_MOVE_UP,
    INPUT_ACTION_MOVE_DOWN,
    INPUT_ACTION_SHOOT,
    INPUT_ACTION_PAUSE,
    INPUT_ACTION_MENU,
    INPUT_ACTION_CONFIRM,
    INPUT_ACTION_CANCEL,
    INPUT_ACTION_EDITOR_PLACE,
    INPUT_ACTION_EDITOR_DELETE,
    INPUT_ACTION_EDITOR_SELECT,
    INPUT_ACTION_EDITOR_UNDO,
    INPUT_ACTION_EDITOR_REDO,
    INPUT_ACTION_EDITOR_SAVE,
    INPUT_ACTION_EDITOR_LOAD,
    INPUT_ACTION_FULLSCREEN,
    INPUT_ACTION_MINI_WINDOW,
    INPUT_ACTION_QUICK_RESTART,
    INPUT_ACTION_POWERUP_1,
    INPUT_ACTION_POWERUP_2,
    INPUT_ACTION_POWERUP_3,
    INPUT_ACTION_POWERUP_4,
    INPUT_ACTION_POWERUP_5,
    INPUT_ACTION_COUNT
};

// Input device types
enum InputDevice {
    INPUT_DEVICE_KEYBOARD,
    INPUT_DEVICE_MOUSE,
    INPUT_DEVICE_CONTROLLER,
    INPUT_DEVICE_TOUCH
};

// Input binding structure
struct InputBinding {
    InputDevice device;
    union {
        SDL_Scancode keyboardKey;
        int mouseButton;
        int controllerButton;
        int controllerAxis;
    };
    bool isAxis;
    float axisThreshold;
    bool invertAxis;
    
    InputBinding() : device(INPUT_DEVICE_KEYBOARD), keyboardKey(SDL_SCANCODE_UNKNOWN),
                    isAxis(false), axisThreshold(0.5f), invertAxis(false) {}
};

// Input state structure
struct InputState {
    bool pressed;
    bool held;
    bool released;
    float value; // For analog inputs
    float previousValue;
    
    InputState() : pressed(false), held(false), released(false), value(0.0f), previousValue(0.0f) {}
};

// Input event callback function type
using InputCallback = std::function<void(const SDL_Event& event)>;

// Input action callback function type
using ActionCallback = std::function<void(float value)>;

class InputManager {
private:
    // Input states
    InputState keyStates[SDL_NUM_SCANCODES];
    InputState mouseButtonStates[5]; // Left, Middle, Right, X1, X2
    InputState controllerButtonStates[SDL_CONTROLLER_BUTTON_MAX];
    float controllerAxisValues[SDL_CONTROLLER_AXIS_MAX];
    
    // Input bindings
    std::unordered_map<InputAction, InputBinding> actionBindings;
    
    // Controller state
    SDL_GameController* controller;
    int controllerIndex;
    bool controllerConnected;
    
    // Mouse state
    int mouseX, mouseY;
    int mouseRelativeX, mouseRelativeY;
    bool mouseRelativeMode;
    
    // Keyboard state
    Uint8* keyboardState;
    
    // Event callbacks
    std::vector<InputCallback> eventCallbacks;
    
    // Action callbacks
    std::unordered_map<InputAction, std::vector<ActionCallback>> actionCallbacks;
    
    // Input configuration
    struct InputConfig {
        bool enableController;
        bool enableMouse;
        bool enableKeyboard;
        bool enableRelativeMouse;
        float controllerDeadzone;
        float mouseSensitivity;
        bool enableControllerRumble;
        bool enableControllerLED;
        
        InputConfig() : enableController(true), enableMouse(true), enableKeyboard(true),
                       enableRelativeMouse(false), controllerDeadzone(0.2f),
                       mouseSensitivity(1.0f), enableControllerRumble(true),
                       enableControllerLED(true) {}
    } config;
    
    // Input history for debugging
    struct InputHistory {
        SDL_Event event;
        float timestamp;
        InputDevice device;
    };
    
    std::vector<InputHistory> inputHistory;
    const size_t maxHistorySize = 100;
    
public:
    InputManager();
    ~InputManager();
    
    bool init();
    void cleanup();
    
    // Input handling
    void handleEvents();
    void processEvent(const SDL_Event& event);
    
    // State queries
    bool isKeyPressed(SDL_Scancode key) const;
    bool isKeyHeld(SDL_Scancode key) const;
    bool isKeyReleased(SDL_Scancode key) const;
    
    bool isMouseButtonPressed(int button) const;
    bool isMouseButtonHeld(int button) const;
    bool isMouseButtonReleased(int button) const;
    
    bool isControllerButtonPressed(int button) const;
    bool isControllerButtonHeld(int button) const;
    bool isControllerButtonReleased(int button) const;
    
    float getControllerAxisValue(int axis) const;
    bool isControllerAxisActive(int axis, float threshold = 0.5f) const;
    
    // Mouse position
    int getMouseX() const { return mouseX; }
    int getMouseY() const { return mouseY; }
    int getMouseRelativeX() const { return mouseRelativeX; }
    int getMouseRelativeY() const { return mouseRelativeY; }
    
    // Action system
    void bindAction(InputAction action, const InputBinding& binding);
    void unbindAction(InputAction action);
    bool isActionPressed(InputAction action) const;
    bool isActionHeld(InputAction action) const;
    bool isActionReleased(InputAction action) const;
    float getActionValue(InputAction action) const;
    
    // Callback system
    void addEventCallback(InputCallback callback);
    void removeEventCallback(InputCallback callback);
    
    void addActionCallback(InputAction action, ActionCallback callback);
    void removeActionCallback(InputAction action, ActionCallback callback);
    
    // Controller management
    bool initController();
    void closeController();
    bool isControllerConnected() const { return controllerConnected; }
    SDL_GameController* getController() const { return controller; }
    
    // Controller vibration
    void rumbleController(float leftIntensity, float rightIntensity, uint32_t duration);
    void stopControllerRumble();
    
    // Controller LED
    void setControllerLED(Uint8 red, Uint8 green, Uint8 blue);
    
    // Configuration
    void setControllerEnabled(bool enabled);
    void setMouseEnabled(bool enabled);
    void setKeyboardEnabled(bool enabled);
    void setRelativeMouseEnabled(bool enabled);
    
    void setControllerDeadzone(float deadzone);
    void setMouseSensitivity(float sensitivity);
    
    bool isControllerEnabled() const { return config.enableController; }
    bool isMouseEnabled() const { return config.enableMouse; }
    bool isKeyboardEnabled() const { return config.enableKeyboard; }
    bool isRelativeMouseEnabled() const { return config.enableRelativeMouse; }
    
    float getControllerDeadzone() const { return config.controllerDeadzone; }
    float getMouseSensitivity() const { return config.mouseSensitivity; }
    
    // Input mapping helpers
    InputBinding createKeyboardBinding(SDL_Scancode key);
    InputBinding createMouseBinding(int button);
    InputBinding createControllerButtonBinding(int button);
    InputBinding createControllerAxisBinding(int axis, float threshold = 0.5f, bool invert = false);
    
    // Default bindings
    void setDefaultBindings();
    
    // Input history (for debugging)
    void addInputToHistory(const SDL_Event& event, InputDevice device);
    const std::vector<InputHistory>& getInputHistory() const { return inputHistory; }
    void clearInputHistory();
    
    // Input state reset
    void resetInputStates();
    
    // Input polling
    void pollInput();
    
    // Input validation
    bool validateBindings() const;
    void printBindings() const;
    
    // Input device info
    std::string getKeyName(SDL_Scancode key) const;
    std::string getMouseButtonName(int button) const;
    std::string getControllerButtonName(int button) const;
    std::string getControllerAxisName(int axis) const;
    
    // Input state serialization
    std::string serializeInputState() const;
    void deserializeInputState(const std::string& data);
    
    // Input recording/playback (for testing)
    void startRecording();
    void stopRecording();
    void startPlayback();
    void stopPlayback();
    bool isRecording() const;
    bool isPlayingBack() const;
    
private:
    // Input processing helpers
    void processKeyboardEvent(const SDL_KeyboardEvent& event);
    void processMouseButtonEvent(const SDL_MouseButtonEvent& event);
    void processMouseMotionEvent(const SDL_MouseMotionEvent& event);
    void processMouseWheelEvent(const SDL_MouseWheelEvent& event);
    void processControllerAxisEvent(const SDL_ControllerAxisEvent& event);
    void processControllerButtonEvent(const SDL_ControllerButtonEvent& event);
    void processControllerDeviceEvent(const SDL_ControllerDeviceEvent& event);
    
    // Action processing
    void processAction(InputAction action, float value);
    
    // State update helpers
    void updateKeyStates();
    void updateMouseButtonStates();
    void updateControllerButtonStates();
    void updateControllerAxisValues();
    
    // Controller management helpers
    void scanForControllers();
    void handleControllerAdded(int index);
    void handleControllerRemoved(int index);
    
    // Input validation helpers
    bool isValidKey(SDL_Scancode key) const;
    bool isValidMouseButton(int button) const;
    bool isValidControllerButton(int button) const;
    bool isValidControllerAxis(int axis) const;
    
    // Recording/playback state
    struct RecordingState {
        std::vector<std::pair<SDL_Event, float>> recordedEvents;
        size_t currentPlaybackIndex;
        bool recording;
        bool playing;
        float recordingStartTime;
        
        RecordingState() : currentPlaybackIndex(0), recording(false), playing(false), recordingStartTime(0.0f) {}
    } recordingState;
};

// Input action helper functions
namespace InputActions {
    inline bool isMovementAction(InputAction action) {
        return action == INPUT_ACTION_MOVE_LEFT || action == INPUT_ACTION_MOVE_RIGHT ||
               action == INPUT_ACTION_MOVE_UP || action == INPUT_ACTION_MOVE_DOWN;
    }
    
    inline bool isActionAction(InputAction action) {
        return action == INPUT_ACTION_SHOOT || action == INPUT_ACTION_PAUSE ||
               action == INPUT_ACTION_MENU || action == INPUT_ACTION_CONFIRM ||
               action == INPUT_ACTION_CANCEL;
    }
    
    inline bool isEditorAction(InputAction action) {
        return action == INPUT_ACTION_EDITOR_PLACE || action == INPUT_ACTION_EDITOR_DELETE ||
               action == INPUT_ACTION_EDITOR_SELECT || action == INPUT_ACTION_EDITOR_UNDO ||
               action == INPUT_ACTION_EDITOR_REDO || action == INPUT_ACTION_EDITOR_SAVE ||
               action == INPUT_ACTION_EDITOR_LOAD;
    }
    
    inline bool isSystemAction(InputAction action) {
        return action == INPUT_ACTION_FULLSCREEN || action == INPUT_ACTION_MINI_WINDOW ||
               action == INPUT_ACTION_QUICK_RESTART;
    }
    
    inline bool isPowerupAction(InputAction action) {
        return action >= INPUT_ACTION_POWERUP_1 && action <= INPUT_ACTION_POWERUP_5;
    }
}

#endif // INPUTMANAGER_H