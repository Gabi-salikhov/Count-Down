#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <SDL2/SDL.h>
#include "../core/resourcemanager.h"

// Forward declarations
class Profile;
class HighScore;
class Settings;

// Profile data
struct ProfileData {
    std::string id;
    std::string name;
    std::string avatar;
    int level;
    float experience;
    int totalScore;
    int gamesPlayed;
    int gamesWon;
    float winRate;
    std::map<std::string, int> achievements;
    std::map<std::string, bool> unlockedContent;
    SDL_Color preferredColor;
    
    ProfileData() : level(1), experience(0), totalScore(0), gamesPlayed(0), 
                   gamesWon(0), winRate(0.0f), preferredColor({0, 229, 255, 255}) {}
};

// HighScore entry
struct HighScoreEntry {
    std::string id;
    std::string playerName;
    int score;
    std::string levelName;
    std::string date;
    float completionTime;
    int enemiesDefeated;
    int powerupsCollected;
    
    HighScoreEntry() : score(0), completionTime(0.0f), enemiesDefeated(0), powerupsCollected(0) {}
};

// Settings data
struct SettingsData {
    // Display settings
    int resolutionWidth;
    int resolutionHeight;
    bool fullscreen;
    bool borderless;
    bool miniWindow;
    bool vsync;
    float brightness;
    float contrast;
    float saturation;
    
    // Audio settings
    float masterVolume;
    float musicVolume;
    float sfxVolume;
    float uiVolume;
    bool mute;
    
    // Gameplay settings
    float difficulty;
    bool autoSave;
    int autoSaveInterval;
    bool showTutorial;
    bool showHints;
    bool enableParticles;
    bool enableParallax;
    bool enableShaders;
    
    // Control settings
    std::map<std::string, int> keyBindings;
    std::map<std::string, int> controllerBindings;
    bool invertYAxis;
    float sensitivity;
    bool controllerEnabled;
    
    // Accessibility settings
    bool highContrast;
    bool colorblindMode;
    bool subtitlesEnabled;
    bool textToSpeech;
    float uiScale;
    bool largeText;
    
    // Network settings
    bool onlineEnabled;
    std::string username;
    std::string password;
    bool autoLogin;
    bool cloudSync;
    
    SettingsData() : resolutionWidth(1920), resolutionHeight(1080), fullscreen(false), 
                    borderless(false), miniWindow(false), vsync(true), brightness(1.0f), 
                    contrast(1.0f), saturation(1.0f), masterVolume(0.8f), musicVolume(0.7f), 
                    sfxVolume(0.8f), uiVolume(0.9f), mute(false), difficulty(1.0f), 
                    autoSave(true), autoSaveInterval(300), showTutorial(true), 
                    showHints(true), enableParticles(true), enableParallax(true), 
                    enableShaders(true), invertYAxis(false), sensitivity(1.0f), 
                    controllerEnabled(false), highContrast(false), colorblindMode(false), 
                    subtitlesEnabled(false), textToSpeech(false), uiScale(1.0f), 
                    largeText(false), onlineEnabled(false), autoLogin(false), 
                    cloudSync(false) {}
};

// Profile class
class Profile {
private:
    ProfileData data;
    std::string savePath;
    
public:
    Profile(const std::string& id, const std::string& name);
    ~Profile();
    
    // Core methods
    bool init();
    void cleanup();
    
    // Data management
    bool load();
    bool save() const;
    bool validate() const;
    
    // Profile data access
    const ProfileData& getData() const { return data; }
    ProfileData& getData() { return data; }
    
    // Profile management
    void setName(const std::string& name);
    void setAvatar(const std::string& avatar);
    void setLevel(int level);
    void addExperience(float exp);
    void setTotalScore(int score);
    void incrementGamesPlayed();
    void incrementGamesWon();
    void setWinRate(float rate);
    void unlockAchievement(const std::string& achievement);
    void unlockContent(const std::string& content);
    void setPreferredColor(const SDL_Color& color);
    
    // Getters
    const std::string& getId() const { return data.id; }
    const std::string& getName() const { return data.name; }
    const std::string& getAvatar() const { return data.avatar; }
    int getLevel() const { return data.level; }
    float getExperience() const { return data.experience; }
    int getTotalScore() const { return data.totalScore; }
    int getGamesPlayed() const { return data.gamesPlayed; }
    int getGamesWon() const { return data.gamesWon; }
    float getWinRate() const { return data.winRate; }
    bool hasAchievement(const std::string& achievement) const;
    bool hasUnlockedContent(const std::string& content) const;
    const SDL_Color& getPreferredColor() const { return data.preferredColor; }
    
    // Experience/level management
    float getExperienceToNextLevel() const;
    float getExperienceProgress() const;
    bool canLevelUp() const;
    void levelUp();
    
    // Statistics
    float getAverageScore() const;
    float getAverageCompletionTime() const;
    int getTotalEnemiesDefeated() const;
    int getTotalPowerupsCollected() const;
    
    // Serialization
    static ProfileData deserializeProfile(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeProfile(const ProfileData& data);
    
private:
    void updateWinRate();
};

// HighScoreManager class
class HighScoreManager {
private:
    std::vector<std::unique_ptr<HighScoreEntry>> entries;
    std::string savePath;
    int maxEntries;
    
public:
    HighScoreManager(const std::string& savePath, int maxEntries = 10);
    ~HighScoreManager();
    
    // Core methods
    bool init();
    void cleanup();
    
    // Data management
    bool load();
    bool save() const;
    bool validate() const;
    
    // High score management
    bool addEntry(const HighScoreEntry& entry);
    void removeEntry(const std::string& id);
    void clear();
    bool isHighScore(int score) const;
    int getRank(int score) const;
    
    // Entry access
    const HighScoreEntry* getEntry(size_t index) const;
    const HighScoreEntry* getEntry(const std::string& id) const;
    const std::vector<std::unique_ptr<HighScoreEntry>>& getEntries() const { return entries; }
    
    // Filtering and sorting
    std::vector<std::unique_ptr<HighScoreEntry>> filterByLevel(const std::string& levelName) const;
    std::vector<std::unique_ptr<HighScoreEntry>> filterByDateRange(const std::string& startDate, const std::string& endDate) const;
    std::vector<std::unique_ptr<HighScoreEntry>> sortByScore(bool ascending = false) const;
    std::vector<std::unique_ptr<HighScoreEntry>> sortByTime(bool ascending = true) const;
    
    // Statistics
    int getEntryCount() const { return entries.size(); }
    int getHighestScore() const;
    float getAverageScore() const;
    float getAverageCompletionTime() const;
    
    // Serialization
    static HighScoreEntry deserializeHighScore(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeHighScore(const HighScoreEntry& entry);
};

// SettingsManager class
class SettingsManager {
private:
    SettingsData data;
    std::string savePath;
    
public:
    SettingsManager(const std::string& savePath);
    ~SettingsManager();
    
    // Core methods
    bool init();
    void cleanup();
    
    // Data management
    bool load();
    bool save() const;
    bool validate() const;
    bool resetToDefaults();
    
    // Settings access
    const SettingsData& getData() const { return data; }
    SettingsData& getData() { return data; }
    
    // Display settings
    void setResolution(int width, int height);
    void setFullscreen(bool enabled);
    void setBorderless(bool enabled);
    void setMiniWindow(bool enabled);
    void setVSync(bool enabled);
    void setBrightness(float value);
    void setContrast(float value);
    void setSaturation(float value);
    
    // Audio settings
    void setMasterVolume(float value);
    void setMusicVolume(float value);
    void setSfxVolume(float value);
    void setUiVolume(float value);
    void setMute(bool enabled);
    
    // Gameplay settings
    void setDifficulty(float value);
    void setAutoSave(bool enabled);
    void setAutoSaveInterval(int seconds);
    void setShowTutorial(bool enabled);
    void setShowHints(bool enabled);
    void setEnableParticles(bool enabled);
    void setEnableParallax(bool enabled);
    void setEnableShaders(bool enabled);
    
    // Control settings
    void setKeyBinding(const std::string& action, int key);
    void setControllerBinding(const std::string& action, int button);
    void setInvertYAxis(bool enabled);
    void setSensitivity(float value);
    void setControllerEnabled(bool enabled);
    
    // Accessibility settings
    void setHighContrast(bool enabled);
    void setColorblindMode(bool enabled);
    void setSubtitlesEnabled(bool enabled);
    void setTextToSpeech(bool enabled);
    void setUiScale(float value);
    void setLargeText(bool enabled);
    
    // Network settings
    void setOnlineEnabled(bool enabled);
    void setUsername(const std::string& username);
    void setPassword(const std::string& password);
    void setAutoLogin(bool enabled);
    void setCloudSync(bool enabled);
    
    // Getters
    int getResolutionWidth() const { return data.resolutionWidth; }
    int getResolutionHeight() const { return data.resolutionHeight; }
    bool isFullscreen() const { return data.fullscreen; }
    bool isBorderless() const { return data.borderless; }
    bool isMiniWindow() const { return data.miniWindow; }
    bool isVSync() const { return data.vsync; }
    float getBrightness() const { return data.brightness; }
    float getContrast() const { return data.contrast; }
    float getSaturation() const { return data.saturation; }
    float getMasterVolume() const { return data.masterVolume; }
    float getMusicVolume() const { return data.musicVolume; }
    float getSfxVolume() const { return data.sfxVolume; }
    float getUiVolume() const { return data.uiVolume; }
    bool isMuted() const { return data.mute; }
    float getDifficulty() const { return data.difficulty; }
    bool isAutoSave() const { return data.autoSave; }
    int getAutoSaveInterval() const { return data.autoSaveInterval; }
    bool isTutorialShown() const { return data.showTutorial; }
    bool areHintsShown() const { return data.showHints; }
    bool areParticlesEnabled() const { return data.enableParticles; }
    bool isParallaxEnabled() const { return data.enableParallax; }
    bool areShadersEnabled() const { return data.enableShaders; }
    int getKeyBinding(const std::string& action) const;
    int getControllerBinding(const std::string& action) const;
    bool isInvertYAxis() const { return data.invertYAxis; }
    float getSensitivity() const { return data.sensitivity; }
    bool isControllerEnabled() const { return data.controllerEnabled; }
    bool isHighContrast() const { return data.highContrast; }
    bool isColorblindMode() const { return data.colorblindMode; }
    bool areSubtitlesEnabled() const { return data.subtitlesEnabled; }
    bool isTextToSpeech() const { return data.textToSpeech; }
    float getUiScale() const { return data.uiScale; }
    bool isLargeText() const { return data.largeText; }
    bool isOnlineEnabled() const { return data.onlineEnabled; }
    const std::string& getUsername() const { return data.username; }
    const std::string& getPassword() const { return data.password; }
    bool isAutoLogin() const { return data.autoLogin; }
    bool isCloudSync() const { return data.cloudSync; }
    
    // Serialization
    static SettingsData deserializeSettings(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeSettings(const SettingsData& data);
};

// PersistenceManager class (main interface)
class PersistenceManager {
private:
    std::string saveDirectory;
    std::shared_ptr<SettingsManager> settingsManager;
    std::shared_ptr<HighScoreManager> highScoreManager;
    std::map<std::string, std::shared_ptr<Profile>> profiles;
    std::string currentProfileId;
    
public:
    PersistenceManager(const std::string& saveDirectory);
    ~PersistenceManager();
    
    // Core methods
    bool init();
    void cleanup();
    
    // Directory management
    bool createSaveDirectory();
    bool saveDirectoryExists() const;
    std::string getSavePath(const std::string& filename) const;
    
    // Settings management
    std::shared_ptr<SettingsManager> getSettingsManager() { return settingsManager; }
    bool saveSettings();
    bool loadSettings();
    
    // High score management
    std::shared_ptr<HighScoreManager> getHighScoreManager() { return highScoreManager; }
    bool saveHighScores();
    bool loadHighScores();
    
    // Profile management
    bool createProfile(const std::string& id, const std::string& name);
    bool deleteProfile(const std::string& id);
    bool switchProfile(const std::string& id);
    std::shared_ptr<Profile> getCurrentProfile();
    std::shared_ptr<Profile> getProfile(const std::string& id);
    const std::map<std::string, std::shared_ptr<Profile>>& getAllProfiles() const { return profiles; }
    
    // Save all data
    bool saveAll();
    bool loadAll();
    
    // Utility methods
    std::string generateUniqueId() const;
    std::string getCurrentDateTime() const;
    bool fileExists(const std::string& path) const;
    bool deleteFile(const std::string& path) const;
    bool copyFile(const std::string& src, const std::string& dst) const;
};

#endif // PERSISTENCE_H