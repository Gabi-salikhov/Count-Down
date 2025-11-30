#include "inputmanager.h"
#include <algorithm>
#include <SDL2/SDL.h>
#include <SDL2/SDL_gamecontroller.h>

// Disable specific warnings for these comparisons
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"

InputManager::InputManager() 
    : controller(nullptr)
    , controllerIndex(-1)
    , controllerConnected(false)
    , mouseX(0)
    , mouseY(0)
    , mouseRelativeX(0)
    , mouseRelativeY(0)
    , mouseRelativeMode(false)
    , keyboardState(nullptr) {
    
    // Initialize controller subsystem
    SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
    
    // Set up default bindings
    setDefaultBindings();
}

InputManager::~InputManager() {
    cleanup();
}

bool InputManager::init() {
    // Get keyboard state
    keyboardState = const_cast<Uint8*>(SDL_GetKeyboardState(nullptr));
    
    // Scan for controllers
    scanForControllers();
    
    return true;
}

void InputManager::cleanup() {
    // Close controller
    closeController();
    
    // Clear input history
    clearInputHistory();
    
    // Clear callbacks
    eventCallbacks.clear();
    actionCallbacks.clear();
    
    // Shutdown controller subsystem
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

void InputManager::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        processEvent(event);
    }
}

void InputManager::processEvent(const SDL_Event& event) {
    // Add to input history
    addInputToHistory(event, INPUT_DEVICE_KEYBOARD);
    
    // Call event callbacks
    for (auto& callback : eventCallbacks) {
        callback(event);
    }
    
    // Process based on event type
    switch (event.type) {
        case SDL_KEYDOWN:
        case SDL_KEYUP:
            processKeyboardEvent(event.key);
            break;
            
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP:
            processMouseButtonEvent(event.button);
            break;
            
        case SDL_MOUSEMOTION:
            processMouseMotionEvent(event.motion);
            break;
            
        case SDL_MOUSEWHEEL:
            processMouseWheelEvent(event.wheel);
            break;
            
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP:
            processControllerButtonEvent(event.cbutton);
            break;
            
        case SDL_CONTROLLERAXISMOTION:
            processControllerAxisEvent(event.caxis);
            break;
            
        case SDL_CONTROLLERDEVICEADDED:
            handleControllerAdded(event.cdevice.which);
            break;
            
        case SDL_CONTROLLERDEVICEREMOVED:
            handleControllerRemoved(event.cdevice.which);
            break;
    }
}

bool InputManager::isKeyPressed(SDL_Scancode key) const {
    if (key < 0 || key >= SDL_NUM_SCANCODES) return false;
    return keyStates[key].pressed;
}

bool InputManager::isKeyHeld(SDL_Scancode key) const {
    if (key < 0 || key >= SDL_NUM_SCANCODES) return false;
    return keyStates[key].held;
}

bool InputManager::isKeyReleased(SDL_Scancode key) const {
    if (key < 0 || key >= SDL_NUM_SCANCODES) return false;
    return keyStates[key].released;
}

bool InputManager::isMouseButtonPressed(int button) const {
    if (button < 0 || button >= 5) return false;
    return mouseButtonStates[button].pressed;
}

bool InputManager::isMouseButtonHeld(int button) const {
    if (button < 0 || button >= 5) return false;
    return mouseButtonStates[button].held;
}

bool InputManager::isMouseButtonReleased(int button) const {
    if (button < 0 || button >= 5) return false;
    return mouseButtonStates[button].released;
}

bool InputManager::isControllerButtonPressed(int button) const {
    if (button < 0 || button >= SDL_CONTROLLER_BUTTON_MAX) return false;
    return controllerButtonStates[button].pressed;
}

bool InputManager::isControllerButtonHeld(int button) const {
    if (button < 0 || button >= SDL_CONTROLLER_BUTTON_MAX) return false;
    return controllerButtonStates[button].held;
}

bool InputManager::isControllerButtonReleased(int button) const {
    if (button < 0 || button >= SDL_CONTROLLER_BUTTON_MAX) return false;
    return controllerButtonStates[button].released;
}

float InputManager::getControllerAxisValue(int axis) const {
    if (axis < 0 || axis >= SDL_CONTROLLER_AXIS_MAX) return 0.0f;
    return controllerAxisValues[axis];
}

bool InputManager::isControllerAxisActive(int axis, float threshold) const {
    float value = getControllerAxisValue(axis);
    return value > threshold || value < -threshold;
}

void InputManager::bindAction(InputAction action, const InputBinding& binding) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        actionBindings[action] = binding;
    }
}

void InputManager::unbindAction(InputAction action) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        actionBindings.erase(action);
    }
}

bool InputManager::isActionPressed(InputAction action) const {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    
    auto it = actionBindings.find(action);
    if (it == actionBindings.end()) return false;
    
    const InputBinding& binding = it->second;
    
    switch (binding.device) {
        case INPUT_DEVICE_KEYBOARD:
            return isKeyPressed(binding.keyboardKey);
            
        case INPUT_DEVICE_MOUSE:
            return isMouseButtonPressed(binding.mouseButton);
            
        case INPUT_DEVICE_CONTROLLER:
            if (binding.isAxis) {
                return isControllerAxisActive(binding.controllerAxis, binding.axisThreshold);
            } else {
                return isControllerButtonPressed(binding.controllerButton);
            }
            
        default:
            return false;
    }
}

bool InputManager::isActionHeld(InputAction action) const {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    
    auto it = actionBindings.find(action);
    if (it == actionBindings.end()) return false;
    
    const InputBinding& binding = it->second;
    
    switch (binding.device) {
        case INPUT_DEVICE_KEYBOARD:
            return isKeyHeld(binding.keyboardKey);
            
        case INPUT_DEVICE_MOUSE:
            return isMouseButtonHeld(binding.mouseButton);
            
        case INPUT_DEVICE_CONTROLLER:
            if (binding.isAxis) {
                return isControllerAxisActive(binding.controllerAxis, binding.axisThreshold);
            } else {
                return isControllerButtonHeld(binding.controllerButton);
            }
            
        default:
            return false;
    }
}

bool InputManager::isActionReleased(InputAction action) const {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    
    auto it = actionBindings.find(action);
    if (it == actionBindings.end()) return false;
    
    const InputBinding& binding = it->second;
    
    switch (binding.device) {
        case INPUT_DEVICE_KEYBOARD:
            return isKeyReleased(binding.keyboardKey);
            
        case INPUT_DEVICE_MOUSE:
            return isMouseButtonReleased(binding.mouseButton);
            
        case INPUT_DEVICE_CONTROLLER:
            if (binding.isAxis) {
                return !isControllerAxisActive(binding.controllerAxis, binding.axisThreshold);
            } else {
                return isControllerButtonReleased(binding.controllerButton);
            }
            
        default:
            return false;
    }
}

float InputManager::getActionValue(InputAction action) const {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return 0.0f;
    
    auto it = actionBindings.find(action);
    if (it == actionBindings.end()) return 0.0f;
    
    const InputBinding& binding = it->second;
    
    switch (binding.device) {
        case INPUT_DEVICE_KEYBOARD:
            return isKeyPressed(binding.keyboardKey) ? 1.0f : 0.0f;
            
        case INPUT_DEVICE_MOUSE:
            return isMouseButtonPressed(binding.mouseButton) ? 1.0f : 0.0f;
            
        case INPUT_DEVICE_CONTROLLER:
            if (binding.isAxis) {
                float value = getControllerAxisValue(binding.controllerAxis);
                if (binding.invertAxis) value = -value;
                return value;
            } else {
                return isControllerButtonPressed(binding.controllerButton) ? 1.0f : 0.0f;
            }
            
        default:
            return 0.0f;
    }
}

void InputManager::addEventCallback(InputCallback callback) {
    eventCallbacks.push_back(callback);
}

void InputManager::removeEventCallback(InputCallback callback) {
    eventCallbacks.erase(
        std::remove_if(eventCallbacks.begin(), eventCallbacks.end(),
            [&callback](const InputCallback& cb) {
                return cb.target_type() == callback.target_type() &&
                       cb.target<InputCallback>() == callback.target<InputCallback>();
            }),
        eventCallbacks.end());
}

void InputManager::addActionCallback(InputAction action, ActionCallback callback) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        actionCallbacks[action].push_back(callback);
    }
}

void InputManager::removeActionCallback(InputAction action, ActionCallback callback) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        auto& callbacks = actionCallbacks[action];
        callbacks.erase(
            std::remove_if(callbacks.begin(), callbacks.end(),
                [&callback](const ActionCallback& cb) {
                    return cb.target_type() == callback.target_type() &&
                           cb.target<ActionCallback>() == callback.target<ActionCallback>();
                }),
            callbacks.end());
    }
}

bool InputManager::initController() {
    if (controllerConnected) return true;
    
    // Try to open the first available controller
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) {
                controllerIndex = i;
                controllerConnected = true;
                printf("Controller %d connected: %s\n", i, SDL_GameControllerName(controller));
                return true;
            }
        }
    }
    
    return false;
}

void InputManager::closeController() {
    if (controller) {
        SDL_GameControllerClose(controller);
        controller = nullptr;
        controllerIndex = -1;
        controllerConnected = false;
    }
}

void InputManager::rumbleController(float leftIntensity, float rightIntensity, uint32_t duration) {
    if (controllerConnected && controller) {
        SDL_GameControllerRumble(controller, 
                                static_cast<Uint16>(leftIntensity * 65535), 
                                static_cast<Uint16>(rightIntensity * 65535), 
                                duration);
    }
}

void InputManager::stopControllerRumble() {
    if (controllerConnected && controller) {
        SDL_GameControllerRumble(controller, 0, 0, 0);
    }
}

void InputManager::setControllerLED(Uint8 red, Uint8 green, Uint8 blue) {
    if (controllerConnected && controller) {
        SDL_GameControllerSetLED(controller, red, green, blue);
    }
}

void InputManager::setControllerEnabled(bool enabled) {
    config.enableController = enabled;
    if (!enabled) {
        closeController();
    }
}

void InputManager::setMouseEnabled(bool enabled) {
    config.enableMouse = enabled;
}

void InputManager::setKeyboardEnabled(bool enabled) {
    config.enableKeyboard = enabled;
}

void InputManager::setRelativeMouseEnabled(bool enabled) {
    config.enableRelativeMouse = enabled;
    mouseRelativeMode = enabled;
    SDL_SetRelativeMouseMode(enabled ? SDL_TRUE : SDL_FALSE);
}

void InputManager::setControllerDeadzone(float deadzone) {
    config.controllerDeadzone = deadzone;
}

void InputManager::setMouseSensitivity(float sensitivity) {
    config.mouseSensitivity = sensitivity;
}

InputBinding InputManager::createKeyboardBinding(SDL_Scancode key) {
    InputBinding binding;
    binding.device = INPUT_DEVICE_KEYBOARD;
    binding.keyboardKey = key;
    return binding;
}

InputBinding InputManager::createMouseBinding(int button) {
    InputBinding binding;
    binding.device = INPUT_DEVICE_MOUSE;
    binding.mouseButton = button;
    return binding;
}

InputBinding InputManager::createControllerButtonBinding(int button) {
    InputBinding binding;
    binding.device = INPUT_DEVICE_CONTROLLER;
    binding.controllerButton = button;
    binding.isAxis = false;
    return binding;
}

InputBinding InputManager::createControllerAxisBinding(int axis, float threshold, bool invert) {
    InputBinding binding;
    binding.device = INPUT_DEVICE_CONTROLLER;
    binding.controllerAxis = axis;
    binding.isAxis = true;
    binding.axisThreshold = threshold;
    binding.invertAxis = invert;
    return binding;
}

void InputManager::setDefaultBindings() {
    // Movement
    bindAction(INPUT_ACTION_MOVE_LEFT, createKeyboardBinding(SDL_SCANCODE_A));
    bindAction(INPUT_ACTION_MOVE_LEFT, createControllerAxisBinding(SDL_CONTROLLER_AXIS_LEFTX, 0.3f, true));
    
    bindAction(INPUT_ACTION_MOVE_RIGHT, createKeyboardBinding(SDL_SCANCODE_D));
    bindAction(INPUT_ACTION_MOVE_RIGHT, createControllerAxisBinding(SDL_CONTROLLER_AXIS_LEFTX, 0.3f));
    
    bindAction(INPUT_ACTION_MOVE_UP, createKeyboardBinding(SDL_SCANCODE_W));
    bindAction(INPUT_ACTION_MOVE_UP, createControllerAxisBinding(SDL_CONTROLLER_AXIS_LEFTY, 0.3f, true));
    
    bindAction(INPUT_ACTION_MOVE_DOWN, createKeyboardBinding(SDL_SCANCODE_S));
    bindAction(INPUT_ACTION_MOVE_DOWN, createControllerAxisBinding(SDL_CONTROLLER_AXIS_LEFTY, 0.3f));
    
    // Actions
    bindAction(INPUT_ACTION_SHOOT, createKeyboardBinding(SDL_SCANCODE_SPACE));
    bindAction(INPUT_ACTION_SHOOT, createControllerButtonBinding(SDL_CONTROLLER_BUTTON_A));
    bindAction(INPUT_ACTION_SHOOT, createControllerButtonBinding(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
    
    bindAction(INPUT_ACTION_PAUSE, createKeyboardBinding(SDL_SCANCODE_ESCAPE));
    bindAction(INPUT_ACTION_PAUSE, createControllerButtonBinding(SDL_CONTROLLER_BUTTON_START));
    
    bindAction(INPUT_ACTION_MENU, createKeyboardBinding(SDL_SCANCODE_TAB));
    bindAction(INPUT_ACTION_MENU, createControllerButtonBinding(SDL_CONTROLLER_BUTTON_BACK));
    
    // Editor
    bindAction(INPUT_ACTION_EDITOR_PLACE, createKeyboardBinding(SDL_SCANCODE_1));
    bindAction(INPUT_ACTION_EDITOR_DELETE, createKeyboardBinding(SDL_SCANCODE_DELETE));
    bindAction(INPUT_ACTION_EDITOR_UNDO, createKeyboardBinding(SDL_SCANCODE_Z));
    bindAction(INPUT_ACTION_EDITOR_REDO, createKeyboardBinding(SDL_SCANCODE_Y));
    bindAction(INPUT_ACTION_EDITOR_SAVE, createKeyboardBinding(SDL_SCANCODE_S));
    bindAction(INPUT_ACTION_EDITOR_LOAD, createKeyboardBinding(SDL_SCANCODE_L));
    
    // System
    bindAction(INPUT_ACTION_FULLSCREEN, createKeyboardBinding(SDL_SCANCODE_F11));
    bindAction(INPUT_ACTION_MINI_WINDOW, createKeyboardBinding(SDL_SCANCODE_M));
}

void InputManager::addInputToHistory(const SDL_Event& event, InputDevice device) {
    InputHistory history;
    history.event = event;
    history.timestamp = static_cast<float>(SDL_GetTicks()) / 1000.0f;
    history.device = device;
    
    inputHistory.push_back(history);
    
    // Limit history size
    if (inputHistory.size() > maxHistorySize) {
        inputHistory.erase(inputHistory.begin());
    }
}

void InputManager::clearInputHistory() {
    inputHistory.clear();
}

void InputManager::resetInputStates() {
    // Reset all key states
    for (int i = 0; i < SDL_NUM_SCANCODES; ++i) {
        keyStates[i].pressed = false;
        keyStates[i].held = false;
        keyStates[i].released = false;
        keyStates[i].value = 0.0f;
        keyStates[i].previousValue = 0.0f;
    }
    
    // Reset all mouse button states
    for (int i = 0; i < 5; ++i) {
        mouseButtonStates[i].pressed = false;
        mouseButtonStates[i].held = false;
        mouseButtonStates[i].released = false;
        mouseButtonStates[i].value = 0.0f;
        mouseButtonStates[i].previousValue = 0.0f;
    }
    
    // Reset all controller button states
    for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; ++i) {
        controllerButtonStates[i].pressed = false;
        controllerButtonStates[i].held = false;
        controllerButtonStates[i].released = false;
        controllerButtonStates[i].value = 0.0f;
        controllerButtonStates[i].previousValue = 0.0f;
    }
    
    // Reset controller axis values
    for (int i = 0; i < SDL_CONTROLLER_AXIS_MAX; ++i) {
        controllerAxisValues[i] = 0.0f;
    }
}

void InputManager::pollInput() {
    // Update keyboard state
    if (keyboardState) {
        for (int i = 0; i < SDL_NUM_SCANCODES; ++i) {
            bool currentState = keyboardState[i];
            bool previousState = keyStates[i].value > 0.0f;
            
            keyStates[i].pressed = currentState && !previousState;
            keyStates[i].held = currentState;
            keyStates[i].released = !currentState && previousState;
            keyStates[i].previousValue = keyStates[i].value;
            keyStates[i].value = currentState ? 1.0f : 0.0f;
        }
    }
    
    // Update mouse button states
    for (int i = 0; i < 5; ++i) {
        Uint32 state = SDL_GetMouseState(nullptr, nullptr);
        bool currentState = (state & SDL_BUTTON(i)) != 0;
        bool previousState = mouseButtonStates[i].value > 0.0f;
        
        mouseButtonStates[i].pressed = currentState && !previousState;
        mouseButtonStates[i].held = currentState;
        mouseButtonStates[i].released = !currentState && previousState;
        mouseButtonStates[i].previousValue = mouseButtonStates[i].value;
        mouseButtonStates[i].value = currentState ? 1.0f : 0.0f;
    }
    
    // Update controller states
    if (controllerConnected && controller) {
        // Update button states
        for (int i = 0; i < SDL_CONTROLLER_BUTTON_MAX; ++i) {
            bool currentState = SDL_GameControllerGetButton(controller, static_cast<SDL_GameControllerButton>(i)) != 0;
            bool previousState = controllerButtonStates[i].value > 0.0f;
            
            controllerButtonStates[i].pressed = currentState && !previousState;
            controllerButtonStates[i].held = currentState;
            controllerButtonStates[i].released = !currentState && previousState;
            controllerButtonStates[i].previousValue = controllerButtonStates[i].value;
            controllerButtonStates[i].value = currentState ? 1.0f : 0.0f;
        }
        
        // Update axis values
        for (int i = 0; i < SDL_CONTROLLER_AXIS_MAX; ++i) {
            Sint16 value = SDL_GameControllerGetAxis(controller, static_cast<SDL_GameControllerAxis>(i));
            float normalizedValue = value / 32767.0f;
            
            controllerAxisValues[i] = normalizedValue;
        }
    }
}

bool InputManager::validateBindings() const {
    for (const auto& pair : actionBindings) {
        const InputBinding& binding = pair.second;
        
        switch (binding.device) {
            case INPUT_DEVICE_KEYBOARD:
                if (!isValidKey(binding.keyboardKey)) return false;
                break;
                
            case INPUT_DEVICE_MOUSE:
                if (!isValidMouseButton(binding.mouseButton)) return false;
                break;
                
            case INPUT_DEVICE_CONTROLLER:
                if (binding.isAxis) {
                    if (!isValidControllerAxis(binding.controllerAxis)) return false;
                } else {
                    if (!isValidControllerButton(binding.controllerButton)) return false;
                }
                break;
                
            default:
                return false;
        }
    }
    
    return true;
}

void InputManager::printBindings() const {
    printf("Input Bindings:\n");
    
    for (int i = 0; i < INPUT_ACTION_COUNT; ++i) {
        auto it = actionBindings.find(static_cast<InputAction>(i));
        if (it != actionBindings.end()) {
            const InputBinding& binding = it->second;
            
            printf("  %d: ", i);
            
            switch (binding.device) {
                case INPUT_DEVICE_KEYBOARD:
                    printf("Keyboard %s", SDL_GetScancodeName(binding.keyboardKey));
                    break;
                    
                case INPUT_DEVICE_MOUSE:
                    printf("Mouse Button %d", binding.mouseButton);
                    break;
                    
                case INPUT_DEVICE_CONTROLLER:
                    if (binding.isAxis) {
                        printf("Controller Axis %d", binding.controllerAxis);
                    } else {
                        printf("Controller Button %d", binding.controllerButton);
                    }
                    break;
                    
                default:
                    printf("Unknown Device");
                    break;
            }
            
            printf("\n");
        }
    }
}

std::string InputManager::getKeyName(SDL_Scancode key) const {
    return SDL_GetScancodeName(key);
}

std::string InputManager::getMouseButtonName(int button) const {
    switch (button) {
        case SDL_BUTTON_LEFT: return "Left";
        case SDL_BUTTON_MIDDLE: return "Middle";
        case SDL_BUTTON_RIGHT: return "Right";
        case SDL_BUTTON_X1: return "X1";
        case SDL_BUTTON_X2: return "X2";
        default: return "Unknown";
    }
}

std::string InputManager::getControllerButtonName(int button) const {
    return SDL_GameControllerGetStringForButton(static_cast<SDL_GameControllerButton>(button));
}

std::string InputManager::getControllerAxisName(int axis) const {
    return SDL_GameControllerGetStringForAxis(static_cast<SDL_GameControllerAxis>(axis));
}

std::string InputManager::serializeInputState() const {
    // This would serialize the current input state to a string
    // For now, return empty string
    return "";
}

void InputManager::deserializeInputState(const std::string& data) {
    // This would deserialize input state from a string
    // For now, do nothing
    (void)data; // Mark parameter as used to avoid warning
}

void InputManager::startRecording() {
    recordingState.recording = true;
    recordingState.recordingStartTime = static_cast<float>(SDL_GetTicks()) / 1000.0f;
    recordingState.recordedEvents.clear();
}

void InputManager::stopRecording() {
    recordingState.recording = false;
}

void InputManager::startPlayback() {
    if (!recordingState.recordedEvents.empty()) {
        recordingState.playing = true;
        recordingState.currentPlaybackIndex = 0;
    }
}

void InputManager::stopPlayback() {
    recordingState.playing = false;
}

bool InputManager::isRecording() const {
    return recordingState.recording;
}

bool InputManager::isPlayingBack() const {
    return recordingState.playing;
}

void InputManager::processKeyboardEvent(const SDL_KeyboardEvent& event) {
    SDL_Scancode key = event.keysym.scancode;
    
    if (key >= 0 && key < SDL_NUM_SCANCODES) {
        bool currentState = (event.state == SDL_PRESSED);
        bool previousState = keyStates[key].value > 0.0f;
        
        keyStates[key].pressed = currentState && !previousState;
        keyStates[key].held = currentState;
        keyStates[key].released = !currentState && previousState;
        keyStates[key].previousValue = keyStates[key].value;
        keyStates[key].value = currentState ? 1.0f : 0.0f;
        
        // Process actions
        for (const auto& pair : actionBindings) {
            if (pair.second.device == INPUT_DEVICE_KEYBOARD && 
                pair.second.keyboardKey == key) {
                processAction(pair.first, currentState ? 1.0f : 0.0f);
            }
        }
    }
}

void InputManager::processMouseButtonEvent(const SDL_MouseButtonEvent& event) {
    int button = event.button - 1; // Convert to 0-based index
    
    if (button >= 0 && button < 5) {
        bool currentState = (event.state == SDL_PRESSED);
        bool previousState = mouseButtonStates[button].value > 0.0f;
        
        mouseButtonStates[button].pressed = currentState && !previousState;
        mouseButtonStates[button].held = currentState;
        mouseButtonStates[button].released = !currentState && previousState;
        mouseButtonStates[button].previousValue = mouseButtonStates[button].value;
        mouseButtonStates[button].value = currentState ? 1.0f : 0.0f;
        
        // Process actions
        for (const auto& pair : actionBindings) {
            if (pair.second.device == INPUT_DEVICE_MOUSE && 
                pair.second.mouseButton == event.button) {
                processAction(pair.first, currentState ? 1.0f : 0.0f);
            }
        }
    }
}

void InputManager::processMouseMotionEvent(const SDL_MouseMotionEvent& event) {
    mouseX = event.x;
    mouseY = event.y;
    mouseRelativeX = event.xrel;
    mouseRelativeY = event.yrel;
}

void InputManager::processMouseWheelEvent(const SDL_MouseWheelEvent& event) {
    // Mouse wheel events don't have direct action bindings
    // But they can be processed by event callbacks
    (void)event; // Mark parameter as used to avoid warning
}

void InputManager::processControllerAxisEvent(const SDL_ControllerAxisEvent& event) {
    if (event.axis >= 0 && static_cast<int>(event.axis) < SDL_CONTROLLER_AXIS_MAX) {
        float value = event.value / 32767.0f;
        controllerAxisValues[event.axis] = value;
        
        // Process actions
        for (const auto& pair : actionBindings) {
            if (pair.second.device == INPUT_DEVICE_CONTROLLER && 
                pair.second.isAxis && 
                pair.second.controllerAxis == event.axis) {
                
                float threshold = pair.second.axisThreshold;
                bool active = (value > threshold) || (value < -threshold);
                
                if (pair.second.invertAxis) {
                    value = -value;
                }
                
                processAction(pair.first, active ? value : 0.0f);
            }
        }
    }
}

void InputManager::processControllerButtonEvent(const SDL_ControllerButtonEvent& event) {
    if (event.button >= 0 && static_cast<int>(event.button) < SDL_CONTROLLER_BUTTON_MAX) {
        bool currentState = (event.state == SDL_PRESSED);
        bool previousState = controllerButtonStates[event.button].value > 0.0f;
        
        controllerButtonStates[event.button].pressed = currentState && !previousState;
        controllerButtonStates[event.button].held = currentState;
        controllerButtonStates[event.button].released = !currentState && previousState;
        controllerButtonStates[event.button].previousValue = controllerButtonStates[event.button].value;
        controllerButtonStates[event.button].value = currentState ? 1.0f : 0.0f;
        
        // Process actions
        for (const auto& pair : actionBindings) {
            if (pair.second.device == INPUT_DEVICE_CONTROLLER && 
                !pair.second.isAxis && 
                pair.second.controllerButton == event.button) {
                processAction(pair.first, currentState ? 1.0f : 0.0f);
            }
        }
    }
}

void InputManager::processControllerDeviceEvent(const SDL_ControllerDeviceEvent& event) {
    // Handled by handleControllerAdded and handleControllerRemoved
    (void)event; // Mark parameter as used to avoid warning
}

void InputManager::processAction(InputAction action, float value) {
    // Call action callbacks
    auto it = actionCallbacks.find(action);
    if (it != actionCallbacks.end()) {
        for (auto& callback : it->second) {
            callback(value);
        }
    }
}

void InputManager::updateKeyStates() {
    // This is handled in pollInput
}

void InputManager::updateMouseButtonStates() {
    // This is handled in pollInput
}

void InputManager::updateControllerButtonStates() {
    // This is handled in pollInput
}

void InputManager::updateControllerAxisValues() {
    // This is handled in pollInput
}

void InputManager::scanForControllers() {
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            handleControllerAdded(i);
            break; // Just use the first controller found
        }
    }
}

void InputManager::handleControllerAdded(int index) {
    if (!controllerConnected && index >= 0 && index < SDL_NumJoysticks()) {
        if (SDL_IsGameController(index)) {
            controller = SDL_GameControllerOpen(index);
            if (controller) {
                controllerIndex = index;
                controllerConnected = true;
                printf("Controller %d connected: %s\n", index, SDL_GameControllerName(controller));
            }
        }
    }
}

void InputManager::handleControllerRemoved(int index) {
    if (controllerConnected && controllerIndex == index) {
        closeController();
    }
}

bool InputManager::isValidKey(SDL_Scancode key) const {
    return key >= 0 && key < SDL_NUM_SCANCODES;
}

bool InputManager::isValidMouseButton(int button) const {
    return button >= 1 && button <= 5; // SDL_BUTTON_LEFT to SDL_BUTTON_X2
}

bool InputManager::isValidControllerButton(int button) const {
    return button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX;
}

bool InputManager::isValidControllerAxis(int axis) const {
    return axis >= 0 && axis < SDL_CONTROLLER_AXIS_MAX;
}

#pragma GCC diagnostic pop
