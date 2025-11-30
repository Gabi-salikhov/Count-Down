#include "persistence.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <chrono>
#include <sys/stat.h>
#include <sys/types.h>
#include <cerrno>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Profile implementation
Profile::Profile(const std::string& id, const std::string& name)
    : savePath(""), data() {
    data.id = id;
    data.name = name;
}

Profile::~Profile() {
    cleanup();
}

bool Profile::init() {
    // Set default save path
    savePath = "saves/profiles/" + data.id + ".json";
    return true;
}

void Profile::cleanup() {
    // Save profile on cleanup
    save();
}

bool Profile::load() {
    try {
        // Read JSON file
        std::ifstream file(savePath);
        if (!file.is_open()) {
            return false; // File doesn't exist, will create on save
        }
        
        json profileData;
        file >> profileData;
        
        // Load profile data
        data.name = profileData.value("name", data.name);
        data.avatar = profileData.value("avatar", data.avatar);
        data.level = profileData.value("level", data.level);
        data.experience = profileData.value("experience", data.experience);
        data.totalScore = profileData.value("totalScore", data.totalScore);
        data.gamesPlayed = profileData.value("gamesPlayed", data.gamesPlayed);
        data.gamesWon = profileData.value("gamesWon", data.gamesWon);
        data.winRate = profileData.value("winRate", data.winRate);
        
        // Load achievements
        if (profileData.contains("achievements")) {
            for (auto it = profileData["achievements"].begin(); it != profileData["achievements"].end(); ++it) {
                data.achievements[it.key()] = it.value();
            }
        }
        
        // Load unlocked content
        if (profileData.contains("unlockedContent")) {
            for (auto it = profileData["unlockedContent"].begin(); it != profileData["unlockedContent"].end(); ++it) {
                data.unlockedContent[it.key()] = it.value();
            }
        }
        
        // Load preferred color
        if (profileData.contains("preferredColor")) {
            const auto& color = profileData["preferredColor"];
            data.preferredColor.r = color.value("r", 0);
            data.preferredColor.g = color.value("g", 229);
            data.preferredColor.b = color.value("b", 255);
            data.preferredColor.a = color.value("a", 255);
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading profile: " << e.what() << std::endl;
        return false;
    }
}

bool Profile::save() const {
    try {
        // Create save directory if it doesn't exist
        std::string dir = savePath.substr(0, savePath.find_last_of('/'));
        #ifdef _WIN32
            _mkdir(dir.c_str());
        #else
            mkdir(dir.c_str(), 0777);
        #endif
        
        json profileData;
        
        // Save profile data
        profileData["id"] = data.id;
        profileData["name"] = data.name;
        profileData["avatar"] = data.avatar;
        profileData["level"] = data.level;
        profileData["experience"] = data.experience;
        profileData["totalScore"] = data.totalScore;
        profileData["gamesPlayed"] = data.gamesPlayed;
        profileData["gamesWon"] = data.gamesWon;
        profileData["winRate"] = data.winRate;
        
        // Save achievements
        for (const auto& achievement : data.achievements) {
            profileData["achievements"][achievement.first] = achievement.second;
        }
        
        // Save unlocked content
        for (const auto& content : data.unlockedContent) {
            profileData["unlockedContent"][content.first] = content.second;
        }
        
        // Save preferred color
        profileData["preferredColor"] = {
            {"r", data.preferredColor.r},
            {"g", data.preferredColor.g},
            {"b", data.preferredColor.b},
            {"a", data.preferredColor.a}
        };
        
        // Write JSON file
        std::ofstream file(savePath);
        if (!file.is_open()) {
            std::cerr << "Failed to open profile file for writing: " << savePath << std::endl;
            return false;
        }
        
        file << profileData.dump(4); // Pretty print with 4 spaces indentation
        file.close();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving profile: " << e.what() << std::endl;
        return false;
    }
}

bool Profile::validate() const {
    // Validate required fields
    if (data.id.empty()) {
        std::cerr << "Profile ID is empty" << std::endl;
        return false;
    }
    
    if (data.name.empty()) {
        std::cerr << "Profile name is empty" << std::endl;
        return false;
    }
    
    // Validate level and experience
    if (data.level < 1) {
        std::cerr << "Invalid profile level: " << data.level << std::endl;
        return false;
    }
    
    if (data.experience < 0) {
        std::cerr << "Invalid profile experience: " << data.experience << std::endl;
        return false;
    }
    
    // Validate statistics
    if (data.gamesPlayed < 0) {
        std::cerr << "Invalid games played count: " << data.gamesPlayed << std::endl;
        return false;
    }
    
    if (data.gamesWon < 0 || data.gamesWon > data.gamesPlayed) {
        std::cerr << "Invalid games won count: " << data.gamesWon << std::endl;
        return false;
    }
    
    if (data.winRate < 0 || data.winRate > 100) {
        std::cerr << "Invalid win rate: " << data.winRate << std::endl;
        return false;
    }
    
    return true;
}

void Profile::setName(const std::string& name) {
    data.name = name;
}

void Profile::setAvatar(const std::string& avatar) {
    data.avatar = avatar;
}

void Profile::setLevel(int level) {
    data.level = level;
}

void Profile::addExperience(float exp) {
    data.experience += exp;
    
    // Check for level up
    while (canLevelUp()) {
        levelUp();
    }
}

void Profile::setTotalScore(int score) {
    data.totalScore = score;
}

void Profile::incrementGamesPlayed() {
    data.gamesPlayed++;
    updateWinRate();
}

void Profile::incrementGamesWon() {
    data.gamesWon++;
    updateWinRate();
}

void Profile::setWinRate(float rate) {
    data.winRate = rate;
}

void Profile::unlockAchievement(const std::string& achievement) {
    data.achievements[achievement] = 1;
}

void Profile::unlockContent(const std::string& content) {
    data.unlockedContent[content] = true;
}

void Profile::setPreferredColor(const SDL_Color& color) {
    data.preferredColor = color;
}

bool Profile::hasAchievement(const std::string& achievement) const {
    return data.achievements.find(achievement) != data.achievements.end();
}

bool Profile::hasUnlockedContent(const std::string& content) const {
    return data.unlockedContent.find(content) != data.unlockedContent.end();
}

float Profile::getExperienceToNextLevel() const {
    // Simple formula: 100 * level^1.5
    return 100.0f * std::pow(static_cast<float>(data.level), 1.5f);
}

float Profile::getExperienceProgress() const {
    float currentLevelExp = getExperienceToNextLevel();
    float prevLevelExp = data.level > 1 ? 100.0f * std::pow(static_cast<float>(data.level - 1), 1.5f) : 0.0f;
    float levelRange = currentLevelExp - prevLevelExp;
    
    if (levelRange <= 0) return 0.0f;
    
    float progressInLevel = data.experience - prevLevelExp;
    return (progressInLevel / levelRange) * 100.0f;
}

bool Profile::canLevelUp() const {
    return data.experience >= getExperienceToNextLevel();
}

void Profile::levelUp() {
    if (canLevelUp()) {
        data.experience -= getExperienceToNextLevel();
        data.level++;
    }
}

float Profile::getAverageScore() const {
    return data.gamesPlayed > 0 ? static_cast<float>(data.totalScore) / static_cast<float>(data.gamesPlayed) : 0.0f;
}

float Profile::getAverageCompletionTime() const {
    // This would require tracking completion time in the profile
    // For now, return 0
    return 0.0f;
}

int Profile::getTotalEnemiesDefeated() const {
    // This would require tracking enemies defeated in the profile
    // For now, return 0
    return 0;
}

int Profile::getTotalPowerupsCollected() const {
    // This would require tracking powerups collected in the profile
    // For now, return 0
    return 0;
}

void Profile::updateWinRate() {
    if (data.gamesPlayed > 0) {
        data.winRate = (static_cast<float>(data.gamesWon) / static_cast<float>(data.gamesPlayed)) * 100.0f;
    } else {
        data.winRate = 0.0f;
    }
}

ProfileData Profile::deserializeProfile(const std::map<std::string, std::string>& data) {
    ProfileData profile;
    
    // Deserialize properties
    auto it = data.find("id");
    if (it != data.end()) {
        profile.id = it->second;
    }
    
    it = data.find("name");
    if (it != data.end()) {
        profile.name = it->second;
    }
    
    it = data.find("avatar");
    if (it != data.end()) {
        profile.avatar = it->second;
    }
    
    it = data.find("level");
    if (it != data.end()) {
        profile.level = std::stoi(it->second);
    }
    
    it = data.find("experience");
    if (it != data.end()) {
        profile.experience = std::stof(it->second);
    }
    
    it = data.find("totalScore");
    if (it != data.end()) {
        profile.totalScore = std::stoi(it->second);
    }
    
    it = data.find("gamesPlayed");
    if (it != data.end()) {
        profile.gamesPlayed = std::stoi(it->second);
    }
    
    it = data.find("gamesWon");
    if (it != data.end()) {
        profile.gamesWon = std::stoi(it->second);
    }
    
    it = data.find("winRate");
    if (it != data.end()) {
        profile.winRate = std::stof(it->second);
    }
    
    // Deserialize preferred color
    it = data.find("preferredColor_r");
    if (it != data.end()) {
        profile.preferredColor.r = std::stoi(it->second);
    }
    
    it = data.find("preferredColor_g");
    if (it != data.end()) {
        profile.preferredColor.g = std::stoi(it->second);
    }
    
    it = data.find("preferredColor_b");
    if (it != data.end()) {
        profile.preferredColor.b = std::stoi(it->second);
    }
    
    it = data.find("preferredColor_a");
    if (it != data.end()) {
        profile.preferredColor.a = std::stoi(it->second);
    }
    
    return profile;
}

std::map<std::string, std::string> Profile::serializeProfile(const ProfileData& data) {
    std::map<std::string, std::string> serialized;
    
    // Serialize properties
    serialized["id"] = data.id;
    serialized["name"] = data.name;
    serialized["avatar"] = data.avatar;
    serialized["level"] = std::to_string(data.level);
    serialized["experience"] = std::to_string(data.experience);
    serialized["totalScore"] = std::to_string(data.totalScore);
    serialized["gamesPlayed"] = std::to_string(data.gamesPlayed);
    serialized["gamesWon"] = std::to_string(data.gamesWon);
    serialized["winRate"] = std::to_string(data.winRate);
    
    // Serialize preferred color
    serialized["preferredColor_r"] = std::to_string(data.preferredColor.r);
    serialized["preferredColor_g"] = std::to_string(data.preferredColor.g);
    serialized["preferredColor_b"] = std::to_string(data.preferredColor.b);
    serialized["preferredColor_a"] = std::to_string(data.preferredColor.a);
    
    return serialized;
}

// HighScoreManager implementation
HighScoreManager::HighScoreManager(const std::string& savePath, int maxEntries)
    : savePath(savePath), maxEntries(maxEntries) {
}

HighScoreManager::~HighScoreManager() {
    cleanup();
}

bool HighScoreManager::init() {
    return true;
}

void HighScoreManager::cleanup() {
    save();
}

bool HighScoreManager::load() {
    try {
        // Read JSON file
        std::ifstream file(savePath);
        if (!file.is_open()) {
            return false; // File doesn't exist, will create on save
        }
        
        json highScoreData;
        file >> highScoreData;
        
        // Load entries
        entries.clear();
        if (highScoreData.contains("entries")) {
            for (const auto& entryData : highScoreData["entries"]) {
                auto entry = std::make_unique<HighScoreEntry>();
                
                entry->id = entryData.value("id", "");
                entry->playerName = entryData.value("playerName", "");
                entry->score = entryData.value("score", 0);
                entry->levelName = entryData.value("levelName", "");
                entry->date = entryData.value("date", "");
                entry->completionTime = entryData.value("completionTime", 0.0f);
                entry->enemiesDefeated = entryData.value("enemiesDefeated", 0);
                entry->powerupsCollected = entryData.value("powerupsCollected", 0);
                
                entries.push_back(std::move(entry));
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading high scores: " << e.what() << std::endl;
        return false;
    }
}

bool HighScoreManager::save() const {
    try {
        // Create save directory if it doesn't exist
        std::string dir = savePath.substr(0, savePath.find_last_of('/'));
        #ifdef _WIN32
            _mkdir(dir.c_str());
        #else
            mkdir(dir.c_str(), 0777);
        #endif
        
        json highScoreData;
        
        // Save entries
        highScoreData["entries"] = json::array();
        for (const auto& entry : entries) {
            json entryData;
            
            entryData["id"] = entry->id;
            entryData["playerName"] = entry->playerName;
            entryData["score"] = entry->score;
            entryData["levelName"] = entry->levelName;
            entryData["date"] = entry->date;
            entryData["completionTime"] = entry->completionTime;
            entryData["enemiesDefeated"] = entry->enemiesDefeated;
            entryData["powerupsCollected"] = entry->powerupsCollected;
            
            highScoreData["entries"].push_back(entryData);
        }
        
        // Write JSON file
        std::ofstream file(savePath);
        if (!file.is_open()) {
            std::cerr << "Failed to open high score file for writing: " << savePath << std::endl;
            return false;
        }
        
        file << highScoreData.dump(4); // Pretty print with 4 spaces indentation
        file.close();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving high scores: " << e.what() << std::endl;
        return false;
    }
}

bool HighScoreManager::validate() const {
    // Validate all entries
    for (const auto& entry : entries) {
        if (entry->id.empty()) {
            std::cerr << "High score entry has empty ID" << std::endl;
            return false;
        }
        
        if (entry->playerName.empty()) {
            std::cerr << "High score entry has empty player name" << std::endl;
            return false;
        }
        
        if (entry->score < 0) {
            std::cerr << "High score entry has negative score: " << entry->score << std::endl;
            return false;
        }
        
        if (entry->completionTime < 0) {
            std::cerr << "High score entry has negative completion time: " << entry->completionTime << std::endl;
            return false;
        }
        
        if (entry->enemiesDefeated < 0) {
            std::cerr << "High score entry has negative enemies defeated: " << entry->enemiesDefeated << std::endl;
            return false;
        }
        
        if (entry->powerupsCollected < 0) {
            std::cerr << "High score entry has negative powerups collected: " << entry->powerupsCollected << std::endl;
            return false;
        }
    }
    
    return true;
}

bool HighScoreManager::addEntry(const HighScoreEntry& entry) {
    // Validate entry
    if (entry.id.empty() || entry.playerName.empty() || entry.score < 0) {
        return false;
    }
    
    // Create a copy of the entry
    auto newEntry = std::make_unique<HighScoreEntry>(entry);
    
    // Add to entries
    entries.push_back(std::move(newEntry));
    
    // Sort by score (descending)
    std::sort(entries.begin(), entries.end(),
        [](const std::unique_ptr<HighScoreEntry>& a, const std::unique_ptr<HighScoreEntry>& b) {
            return a->score > b->score;
        });
    
    // Remove excess entries if we have more than maxEntries
    if (entries.size() > maxEntries) {
        entries.resize(maxEntries);
    }
    
    return true;
}

void HighScoreManager::removeEntry(const std::string& id) {
    entries.erase(
        std::remove_if(entries.begin(), entries.end(),
            [&id](const std::unique_ptr<HighScoreEntry>& entry) {
                return entry->id == id;
            }),
        entries.end());
}

void HighScoreManager::clear() {
    entries.clear();
}

bool HighScoreManager::isHighScore(int score) const {
    if (entries.size() < maxEntries) {
        return true; // We have room for more entries
    }
    
    // Check if score is higher than the lowest entry
    return score > entries.back()->score;
}

int HighScoreManager::getRank(int score) const {
    int rank = 1;
    for (const auto& entry : entries) {
        if (score <= entry->score) {
            rank++;
        } else {
            break;
        }
    }
    return rank;
}

const HighScoreEntry* HighScoreManager::getEntry(size_t index) const {
    return index < entries.size() ? entries[index].get() : nullptr;
}

const HighScoreEntry* HighScoreManager::getEntry(const std::string& id) const {
    for (const auto& entry : entries) {
        if (entry->id == id) {
            return entry.get();
        }
    }
    return nullptr;
}

std::vector<std::unique_ptr<HighScoreEntry>> HighScoreManager::filterByLevel(const std::string& levelName) const {
    std::vector<std::unique_ptr<HighScoreEntry>> result;
    
    for (const auto& entry : entries) {
        if (entry->levelName == levelName) {
            result.push_back(std::make_unique<HighScoreEntry>(*entry));
        }
    }
    
    return result;
}

std::vector<std::unique_ptr<HighScoreEntry>> HighScoreManager::filterByDateRange(const std::string& startDate, const std::string& endDate) const {
    std::vector<std::unique_ptr<HighScoreEntry>> result;
    
    // This is a simplified implementation - in a real game, you'd want proper date parsing
    for (const auto& entry : entries) {
        if (entry->date >= startDate && entry->date <= endDate) {
            result.push_back(std::make_unique<HighScoreEntry>(*entry));
        }
    }
    
    return result;
}

std::vector<std::unique_ptr<HighScoreEntry>> HighScoreManager::sortByScore(bool ascending) const {
    std::vector<std::unique_ptr<HighScoreEntry>> result;
    
    // Copy all entries
    for (const auto& entry : entries) {
        result.push_back(std::make_unique<HighScoreEntry>(*entry));
    }
    
    // Sort by score
    std::sort(result.begin(), result.end(),
        [ascending](const std::unique_ptr<HighScoreEntry>& a, const std::unique_ptr<HighScoreEntry>& b) {
            return ascending ? a->score < b->score : a->score > b->score;
        });
    
    return result;
}

std::vector<std::unique_ptr<HighScoreEntry>> HighScoreManager::sortByTime(bool ascending) const {
    std::vector<std::unique_ptr<HighScoreEntry>> result;
    
    // Copy all entries
    for (const auto& entry : entries) {
        result.push_back(std::make_unique<HighScoreEntry>(*entry));
    }
    
    // Sort by completion time
    std::sort(result.begin(), result.end(),
        [ascending](const std::unique_ptr<HighScoreEntry>& a, const std::unique_ptr<HighScoreEntry>& b) {
            return ascending ? a->completionTime < b->completionTime : a->completionTime > b->completionTime;
        });
    
    return result;
}

int HighScoreManager::getHighestScore() const {
    if (entries.empty()) return 0;
    return entries[0]->score;
}

float HighScoreManager::getAverageScore() const {
    if (entries.empty()) return 0.0f;
    
    int sum = 0;
    for (const auto& entry : entries) {
        sum += entry->score;
    }
    
    return static_cast<float>(sum) / static_cast<float>(entries.size());
}

float HighScoreManager::getAverageCompletionTime() const {
    if (entries.empty()) return 0.0f;
    
    float sum = 0.0f;
    for (const auto& entry : entries) {
        sum += entry->completionTime;
    }
    
    return sum / static_cast<float>(entries.size());
}

HighScoreEntry HighScoreManager::deserializeHighScore(const std::map<std::string, std::string>& data) {
    HighScoreEntry entry;
    
    // Deserialize properties
    auto it = data.find("id");
    if (it != data.end()) {
        entry.id = it->second;
    }
    
    it = data.find("playerName");
    if (it != data.end()) {
        entry.playerName = it->second;
    }
    
    it = data.find("score");
    if (it != data.end()) {
        entry.score = std::stoi(it->second);
    }
    
    it = data.find("levelName");
    if (it != data.end()) {
        entry.levelName = it->second;
    }
    
    it = data.find("date");
    if (it != data.end()) {
        entry.date = it->second;
    }
    
    it = data.find("completionTime");
    if (it != data.end()) {
        entry.completionTime = std::stof(it->second);
    }
    
    it = data.find("enemiesDefeated");
    if (it != data.end()) {
        entry.enemiesDefeated = std::stoi(it->second);
    }
    
    it = data.find("powerupsCollected");
    if (it != data.end()) {
        entry.powerupsCollected = std::stoi(it->second);
    }
    
    return entry;
}

std::map<std::string, std::string> HighScoreManager::serializeHighScore(const HighScoreEntry& entry) {
    std::map<std::string, std::string> serialized;
    
    // Serialize properties
    serialized["id"] = entry.id;
    serialized["playerName"] = entry.playerName;
    serialized["score"] = std::to_string(entry.score);
    serialized["levelName"] = entry.levelName;
    serialized["date"] = entry.date;
    serialized["completionTime"] = std::to_string(entry.completionTime);
    serialized["enemiesDefeated"] = std::to_string(entry.enemiesDefeated);
    serialized["powerupsCollected"] = std::to_string(entry.powerupsCollected);
    
    return serialized;
}

// SettingsManager implementation
SettingsManager::SettingsManager(const std::string& savePath)
    : savePath(savePath) {
}

SettingsManager::~SettingsManager() {
    cleanup();
}

bool SettingsManager::init() {
    return true;
}

void SettingsManager::cleanup() {
    save();
}

bool SettingsManager::load() {
    try {
        // Read JSON file
        std::ifstream file(savePath);
        if (!file.is_open()) {
            return false; // File doesn't exist, will create on save
        }
        
        json jsonData;
        file >> jsonData;
        
        // Load display settings
        data.resolutionWidth = jsonData.value("resolutionWidth", data.resolutionWidth);
        data.resolutionHeight = jsonData.value("resolutionHeight", data.resolutionHeight);
        data.fullscreen = jsonData.value("fullscreen", data.fullscreen);
        data.borderless = jsonData.value("borderless", data.borderless);
        data.miniWindow = jsonData.value("miniWindow", data.miniWindow);
        data.vsync = jsonData.value("vsync", data.vsync);
        data.brightness = jsonData.value("brightness", data.brightness);
        data.contrast = jsonData.value("contrast", data.contrast);
        data.saturation = jsonData.value("saturation", data.saturation);
        
        // Load audio settings
        data.masterVolume = jsonData.value("masterVolume", data.masterVolume);
        data.musicVolume = jsonData.value("musicVolume", data.musicVolume);
        data.sfxVolume = jsonData.value("sfxVolume", data.sfxVolume);
        data.uiVolume = jsonData.value("uiVolume", data.uiVolume);
        data.mute = jsonData.value("mute", data.mute);
        
        // Load gameplay settings
        data.difficulty = jsonData.value("difficulty", data.difficulty);
        data.autoSave = jsonData.value("autoSave", data.autoSave);
        data.autoSaveInterval = jsonData.value("autoSaveInterval", data.autoSaveInterval);
        data.showTutorial = jsonData.value("showTutorial", data.showTutorial);
        data.showHints = jsonData.value("showHints", data.showHints);
        data.enableParticles = jsonData.value("enableParticles", data.enableParticles);
        data.enableParallax = jsonData.value("enableParallax", data.enableParallax);
        data.enableShaders = jsonData.value("enableShaders", data.enableShaders);
        
        // Load control settings
        if (jsonData.contains("keyBindings")) {
            for (auto it = jsonData["keyBindings"].begin(); it != jsonData["keyBindings"].end(); ++it) {
                data.keyBindings[it.key()] = it.value();
            }
        }
        
        if (jsonData.contains("controllerBindings")) {
            for (auto it = jsonData["controllerBindings"].begin(); it != jsonData["controllerBindings"].end(); ++it) {
                data.controllerBindings[it.key()] = it.value();
            }
        }
        
        data.invertYAxis = jsonData.value("invertYAxis", data.invertYAxis);
        data.sensitivity = jsonData.value("sensitivity", data.sensitivity);
        data.controllerEnabled = jsonData.value("controllerEnabled", data.controllerEnabled);
        
        // Load accessibility settings
        data.highContrast = jsonData.value("highContrast", data.highContrast);
        data.colorblindMode = jsonData.value("colorblindMode", data.colorblindMode);
        data.subtitlesEnabled = jsonData.value("subtitlesEnabled", data.subtitlesEnabled);
        data.textToSpeech = jsonData.value("textToSpeech", data.textToSpeech);
        data.uiScale = jsonData.value("uiScale", data.uiScale);
        data.largeText = jsonData.value("largeText", data.largeText);
        
        // Load network settings
        data.onlineEnabled = jsonData.value("onlineEnabled", data.onlineEnabled);
        data.username = jsonData.value("username", data.username);
        data.password = jsonData.value("password", data.password);
        data.autoLogin = jsonData.value("autoLogin", data.autoLogin);
        data.cloudSync = jsonData.value("cloudSync", data.cloudSync);
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading settings: " << e.what() << std::endl;
        return false;
    }
}

bool SettingsManager::save() const {
    try {
        // Create save directory if it doesn't exist
        std::string dir = savePath.substr(0, savePath.find_last_of('/'));
        #ifdef _WIN32
            _mkdir(dir.c_str());
        #else
            mkdir(dir.c_str(), 0777);
        #endif
        
        json jsonData;
        
        // Save display settings
        jsonData["resolutionWidth"] = data.resolutionWidth;
        jsonData["resolutionHeight"] = data.resolutionHeight;
        jsonData["fullscreen"] = data.fullscreen;
        jsonData["borderless"] = data.borderless;
        jsonData["miniWindow"] = data.miniWindow;
        jsonData["vsync"] = data.vsync;
        jsonData["brightness"] = data.brightness;
        jsonData["contrast"] = data.contrast;
        jsonData["saturation"] = data.saturation;
        
        // Save audio settings
        jsonData["masterVolume"] = data.masterVolume;
        jsonData["musicVolume"] = data.musicVolume;
        jsonData["sfxVolume"] = data.sfxVolume;
        jsonData["uiVolume"] = data.uiVolume;
        jsonData["mute"] = data.mute;
        
        // Save gameplay settings
        jsonData["difficulty"] = data.difficulty;
        jsonData["autoSave"] = data.autoSave;
        jsonData["autoSaveInterval"] = data.autoSaveInterval;
        jsonData["showTutorial"] = data.showTutorial;
        jsonData["showHints"] = data.showHints;
        jsonData["enableParticles"] = data.enableParticles;
        jsonData["enableParallax"] = data.enableParallax;
        jsonData["enableShaders"] = data.enableShaders;
        
        // Save control settings
        for (const auto& binding : data.keyBindings) {
            jsonData["keyBindings"][binding.first] = binding.second;
        }
        
        for (const auto& binding : data.controllerBindings) {
            jsonData["controllerBindings"][binding.first] = binding.second;
        }
        
        jsonData["invertYAxis"] = data.invertYAxis;
        jsonData["sensitivity"] = data.sensitivity;
        jsonData["controllerEnabled"] = data.controllerEnabled;
        
        // Save accessibility settings
        jsonData["highContrast"] = data.highContrast;
        jsonData["colorblindMode"] = data.colorblindMode;
        jsonData["subtitlesEnabled"] = data.subtitlesEnabled;
        jsonData["textToSpeech"] = data.textToSpeech;
        jsonData["uiScale"] = data.uiScale;
        jsonData["largeText"] = data.largeText;
        
        // Save network settings
        jsonData["onlineEnabled"] = data.onlineEnabled;
        jsonData["username"] = data.username;
        jsonData["password"] = data.password;
        jsonData["autoLogin"] = data.autoLogin;
        jsonData["cloudSync"] = data.cloudSync;
        
        // Write JSON file
        std::ofstream file(savePath);
        if (!file.is_open()) {
            std::cerr << "Failed to open settings file for writing: " << savePath << std::endl;
            return false;
        }
        
        file << jsonData.dump(4); // Pretty print with 4 spaces indentation
        file.close();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving settings: " << e.what() << std::endl;
        return false;
    }
}

bool SettingsManager::validate() const {
    // Validate display settings
    if (data.resolutionWidth <= 0 || data.resolutionHeight <= 0) {
        std::cerr << "Invalid resolution: " << data.resolutionWidth << "x" << data.resolutionHeight << std::endl;
        return false;
    }
    
    // Validate audio settings
    if (data.masterVolume < 0 || data.masterVolume > 1) {
        std::cerr << "Invalid master volume: " << data.masterVolume << std::endl;
        return false;
    }
    
    if (data.musicVolume < 0 || data.musicVolume > 1) {
        std::cerr << "Invalid music volume: " << data.musicVolume << std::endl;
        return false;
    }
    
    if (data.sfxVolume < 0 || data.sfxVolume > 1) {
        std::cerr << "Invalid SFX volume: " << data.sfxVolume << std::endl;
        return false;
    }
    
    if (data.uiVolume < 0 || data.uiVolume > 1) {
        std::cerr << "Invalid UI volume: " << data.uiVolume << std::endl;
        return false;
    }
    
    // Validate gameplay settings
    if (data.difficulty < 0 || data.difficulty > 2) {
        std::cerr << "Invalid difficulty: " << data.difficulty << std::endl;
        return false;
    }
    
    if (data.autoSaveInterval < 60 || data.autoSaveInterval > 3600) {
        std::cerr << "Invalid auto save interval: " << data.autoSaveInterval << " seconds" << std::endl;
        return false;
    }
    
    // Validate accessibility settings
    if (data.uiScale < 0.5 || data.uiScale > 2.0) {
        std::cerr << "Invalid UI scale: " << data.uiScale << std::endl;
        return false;
    }
    
    return true;
}

bool SettingsManager::resetToDefaults() {
    // Reset to default values
    data = SettingsData();
    return true;
}

// Display settings
void SettingsManager::setResolution(int width, int height) {
    data.resolutionWidth = width;
    data.resolutionHeight = height;
}

void SettingsManager::setFullscreen(bool enabled) {
    data.fullscreen = enabled;
}

void SettingsManager::setBorderless(bool enabled) {
    data.borderless = enabled;
}

void SettingsManager::setMiniWindow(bool enabled) {
    data.miniWindow = enabled;
}

void SettingsManager::setVSync(bool enabled) {
    data.vsync = enabled;
}

void SettingsManager::setBrightness(float value) {
    data.brightness = value;
}

void SettingsManager::setContrast(float value) {
    data.contrast = value;
}

void SettingsManager::setSaturation(float value) {
    data.saturation = value;
}

// Audio settings
void SettingsManager::setMasterVolume(float value) {
    data.masterVolume = value;
}

void SettingsManager::setMusicVolume(float value) {
    data.musicVolume = value;
}

void SettingsManager::setSfxVolume(float value) {
    data.sfxVolume = value;
}

void SettingsManager::setUiVolume(float value) {
    data.uiVolume = value;
}

void SettingsManager::setMute(bool enabled) {
    data.mute = enabled;
}

// Gameplay settings
void SettingsManager::setDifficulty(float value) {
    data.difficulty = value;
}

void SettingsManager::setAutoSave(bool enabled) {
    data.autoSave = enabled;
}

void SettingsManager::setAutoSaveInterval(int seconds) {
    data.autoSaveInterval = seconds;
}

void SettingsManager::setShowTutorial(bool enabled) {
    data.showTutorial = enabled;
}

void SettingsManager::setShowHints(bool enabled) {
    data.showHints = enabled;
}

void SettingsManager::setEnableParticles(bool enabled) {
    data.enableParticles = enabled;
}

void SettingsManager::setEnableParallax(bool enabled) {
    data.enableParallax = enabled;
}

void SettingsManager::setEnableShaders(bool enabled) {
    data.enableShaders = enabled;
}

// Control settings
void SettingsManager::setKeyBinding(const std::string& action, int key) {
    data.keyBindings[action] = key;
}

void SettingsManager::setControllerBinding(const std::string& action, int button) {
    data.controllerBindings[action] = button;
}

void SettingsManager::setInvertYAxis(bool enabled) {
    data.invertYAxis = enabled;
}

void SettingsManager::setSensitivity(float value) {
    data.sensitivity = value;
}

void SettingsManager::setControllerEnabled(bool enabled) {
    data.controllerEnabled = enabled;
}

// Accessibility settings
void SettingsManager::setHighContrast(bool enabled) {
    data.highContrast = enabled;
}

void SettingsManager::setColorblindMode(bool enabled) {
    data.colorblindMode = enabled;
}

void SettingsManager::setSubtitlesEnabled(bool enabled) {
    data.subtitlesEnabled = enabled;
}

void SettingsManager::setTextToSpeech(bool enabled) {
    data.textToSpeech = enabled;
}

void SettingsManager::setUiScale(float value) {
    data.uiScale = value;
}

void SettingsManager::setLargeText(bool enabled) {
    data.largeText = enabled;
}

// Network settings
void SettingsManager::setOnlineEnabled(bool enabled) {
    data.onlineEnabled = enabled;
}

void SettingsManager::setUsername(const std::string& username) {
    data.username = username;
}

void SettingsManager::setPassword(const std::string& password) {
    data.password = password;
}

void SettingsManager::setAutoLogin(bool enabled) {
    data.autoLogin = enabled;
}

void SettingsManager::setCloudSync(bool enabled) {
    data.cloudSync = enabled;
}

// Getters
int SettingsManager::getKeyBinding(const std::string& action) const {
    auto it = data.keyBindings.find(action);
    return it != data.keyBindings.end() ? it->second : 0;
}

int SettingsManager::getControllerBinding(const std::string& action) const {
    auto it = data.controllerBindings.find(action);
    return it != data.controllerBindings.end() ? it->second : 0;
}

SettingsData SettingsManager::deserializeSettings(const std::map<std::string, std::string>& data) {
    SettingsData settings;
    
    // Deserialize properties
    auto it = data.find("resolutionWidth");
    if (it != data.end()) {
        settings.resolutionWidth = std::stoi(it->second);
    }
    
    it = data.find("resolutionHeight");
    if (it != data.end()) {
        settings.resolutionHeight = std::stoi(it->second);
    }
    
    it = data.find("fullscreen");
    if (it != data.end()) {
        settings.fullscreen = it->second == "true";
    }
    
    it = data.find("borderless");
    if (it != data.end()) {
        settings.borderless = it->second == "true";
    }
    
    it = data.find("miniWindow");
    if (it != data.end()) {
        settings.miniWindow = it->second == "true";
    }
    
    it = data.find("vsync");
    if (it != data.end()) {
        settings.vsync = it->second == "true";
    }
    
    it = data.find("brightness");
    if (it != data.end()) {
        settings.brightness = std::stof(it->second);
    }
    
    it = data.find("contrast");
    if (it != data.end()) {
        settings.contrast = std::stof(it->second);
    }
    
    it = data.find("saturation");
    if (it != data.end()) {
        settings.saturation = std::stof(it->second);
    }
    
    it = data.find("masterVolume");
    if (it != data.end()) {
        settings.masterVolume = std::stof(it->second);
    }
    
    it = data.find("musicVolume");
    if (it != data.end()) {
        settings.musicVolume = std::stof(it->second);
    }
    
    it = data.find("sfxVolume");
    if (it != data.end()) {
        settings.sfxVolume = std::stof(it->second);
    }
    
    it = data.find("uiVolume");
    if (it != data.end()) {
        settings.uiVolume = std::stof(it->second);
    }
    
    it = data.find("mute");
    if (it != data.end()) {
        settings.mute = it->second == "true";
    }
    
    it = data.find("difficulty");
    if (it != data.end()) {
        settings.difficulty = std::stof(it->second);
    }
    
    it = data.find("autoSave");
    if (it != data.end()) {
        settings.autoSave = it->second == "true";
    }
    
    it = data.find("autoSaveInterval");
    if (it != data.end()) {
        settings.autoSaveInterval = std::stoi(it->second);
    }
    
    it = data.find("showTutorial");
    if (it != data.end()) {
        settings.showTutorial = it->second == "true";
    }
    
    it = data.find("showHints");
    if (it != data.end()) {
        settings.showHints = it->second == "true";
    }
    
    it = data.find("enableParticles");
    if (it != data.end()) {
        settings.enableParticles = it->second == "true";
    }
    
    it = data.find("enableParallax");
    if (it != data.end()) {
        settings.enableParallax = it->second == "true";
    }
    
    it = data.find("enableShaders");
    if (it != data.end()) {
        settings.enableShaders = it->second == "true";
    }
    
    it = data.find("invertYAxis");
    if (it != data.end()) {
        settings.invertYAxis = it->second == "true";
    }
    
    it = data.find("sensitivity");
    if (it != data.end()) {
        settings.sensitivity = std::stof(it->second);
    }
    
    it = data.find("controllerEnabled");
    if (it != data.end()) {
        settings.controllerEnabled = it->second == "true";
    }
    
    it = data.find("highContrast");
    if (it != data.end()) {
        settings.highContrast = it->second == "true";
    }
    
    it = data.find("colorblindMode");
    if (it != data.end()) {
        settings.colorblindMode = it->second == "true";
    }
    
    it = data.find("subtitlesEnabled");
    if (it != data.end()) {
        settings.subtitlesEnabled = it->second == "true";
    }
    
    it = data.find("textToSpeech");
    if (it != data.end()) {
        settings.textToSpeech = it->second == "true";
    }
    
    it = data.find("uiScale");
    if (it != data.end()) {
        settings.uiScale = std::stof(it->second);
    }
    
    it = data.find("largeText");
    if (it != data.end()) {
        settings.largeText = it->second == "true";
    }
    
    it = data.find("onlineEnabled");
    if (it != data.end()) {
        settings.onlineEnabled = it->second == "true";
    }
    
    it = data.find("username");
    if (it != data.end()) {
        settings.username = it->second;
    }
    
    it = data.find("password");
    if (it != data.end()) {
        settings.password = it->second;
    }
    
    it = data.find("autoLogin");
    if (it != data.end()) {
        settings.autoLogin = it->second == "true";
    }
    
    it = data.find("cloudSync");
    if (it != data.end()) {
        settings.cloudSync = it->second == "true";
    }
    
    return settings;
}

std::map<std::string, std::string> SettingsManager::serializeSettings(const SettingsData& data) {
    std::map<std::string, std::string> serialized;
    
    // Serialize properties
    serialized["resolutionWidth"] = std::to_string(data.resolutionWidth);
    serialized["resolutionHeight"] = std::to_string(data.resolutionHeight);
    serialized["fullscreen"] = data.fullscreen ? "true" : "false";
    serialized["borderless"] = data.borderless ? "true" : "false";
    serialized["miniWindow"] = data.miniWindow ? "true" : "false";
    serialized["vsync"] = data.vsync ? "true" : "false";
    serialized["brightness"] = std::to_string(data.brightness);
    serialized["contrast"] = std::to_string(data.contrast);
    serialized["saturation"] = std::to_string(data.saturation);
    serialized["masterVolume"] = std::to_string(data.masterVolume);
    serialized["musicVolume"] = std::to_string(data.musicVolume);
    serialized["sfxVolume"] = std::to_string(data.sfxVolume);
    serialized["uiVolume"] = std::to_string(data.uiVolume);
    serialized["mute"] = data.mute ? "true" : "false";
    serialized["difficulty"] = std::to_string(data.difficulty);
    serialized["autoSave"] = data.autoSave ? "true" : "false";
    serialized["autoSaveInterval"] = std::to_string(data.autoSaveInterval);
    serialized["showTutorial"] = data.showTutorial ? "true" : "false";
    serialized["showHints"] = data.showHints ? "true" : "false";
    serialized["enableParticles"] = data.enableParticles ? "true" : "false";
    serialized["enableParallax"] = data.enableParallax ? "true" : "false";
    serialized["enableShaders"] = data.enableShaders ? "true" : "false";
    serialized["invertYAxis"] = data.invertYAxis ? "true" : "false";
    serialized["sensitivity"] = std::to_string(data.sensitivity);
    serialized["controllerEnabled"] = data.controllerEnabled ? "true" : "false";
    serialized["highContrast"] = data.highContrast ? "true" : "false";
    serialized["colorblindMode"] = data.colorblindMode ? "true" : "false";
    serialized["subtitlesEnabled"] = data.subtitlesEnabled ? "true" : "false";
    serialized["textToSpeech"] = data.textToSpeech ? "true" : "false";
    serialized["uiScale"] = std::to_string(data.uiScale);
    serialized["largeText"] = data.largeText ? "true" : "false";
    serialized["onlineEnabled"] = data.onlineEnabled ? "true" : "false";
    serialized["username"] = data.username;
    serialized["password"] = data.password;
    serialized["autoLogin"] = data.autoLogin ? "true" : "false";
    serialized["cloudSync"] = data.cloudSync ? "true" : "false";
    
    return serialized;
}

// PersistenceManager implementation
PersistenceManager::PersistenceManager(const std::string& saveDirectory)
    : saveDirectory(saveDirectory),
      settingsManager(std::make_shared<SettingsManager>(saveDirectory + "/settings.json")),
      highScoreManager(std::make_shared<HighScoreManager>(saveDirectory + "/highscores.json", 10)),
      currentProfileId("") {
}

PersistenceManager::~PersistenceManager() {
    cleanup();
}

bool PersistenceManager::init() {
    // Create save directory
    if (!createSaveDirectory()) {
        return false;
    }
    
    // Initialize managers
    if (!settingsManager->init()) {
        return false;
    }
    
    if (!highScoreManager->init()) {
        return false;
    }
    
    return true;
}

void PersistenceManager::cleanup() {
    // Save all data
    saveAll();
}

bool PersistenceManager::createSaveDirectory() {
    #ifdef _WIN32
        return _mkdir(saveDirectory.c_str()) == 0 || errno == EEXIST;
    #else
        return mkdir(saveDirectory.c_str(), 0777) == 0 || errno == EEXIST;
    #endif
}

bool PersistenceManager::saveDirectoryExists() const {
    #ifdef _WIN32
        struct _stat info;
        if (_stat(saveDirectory.c_str(), &info) != 0) {
            return false;
        }
        return (info.st_mode & _S_IFDIR) != 0;
    #else
        struct stat info;
        if (stat(saveDirectory.c_str(), &info) != 0) {
            return false;
        }
        return (info.st_mode & S_IFDIR) != 0;
    #endif
}

std::string PersistenceManager::getSavePath(const std::string& filename) const {
    return saveDirectory + "/" + filename;
}

bool PersistenceManager::saveSettings() {
    return settingsManager->save();
}

bool PersistenceManager::loadSettings() {
    return settingsManager->load();
}

bool PersistenceManager::saveHighScores() {
    return highScoreManager->save();
}

bool PersistenceManager::loadHighScores() {
    return highScoreManager->load();
}

bool PersistenceManager::createProfile(const std::string& id, const std::string& name) {
    // Check if profile already exists
    if (profiles.find(id) != profiles.end()) {
        return false;
    }
    
    // Create new profile
    auto profile = std::make_shared<Profile>(id, name);
    if (!profile->init()) {
        return false;
    }
    
    // Add to profiles map
    profiles[id] = profile;
    
    // If this is the first profile, set it as current
    if (currentProfileId.empty()) {
        currentProfileId = id;
    }
    
    return true;
}

bool PersistenceManager::deleteProfile(const std::string& id) {
    // Don't allow deleting the current profile
    if (id == currentProfileId) {
        return false;
    }
    
    // Remove from profiles map
    profiles.erase(id);
    
    return true;
}

bool PersistenceManager::switchProfile(const std::string& id) {
    // Check if profile exists
    if (profiles.find(id) == profiles.end()) {
        return false;
    }
    
    // Set as current profile
    currentProfileId = id;
    
    return true;
}

std::shared_ptr<Profile> PersistenceManager::getCurrentProfile() {
    if (currentProfileId.empty()) {
        return nullptr;
    }
    
    return profiles[currentProfileId];
}

std::shared_ptr<Profile> PersistenceManager::getProfile(const std::string& id) {
    auto it = profiles.find(id);
    return it != profiles.end() ? it->second : nullptr;
}

bool PersistenceManager::saveAll() {
    bool success = true;
    
    // Save settings
    if (!saveSettings()) {
        success = false;
    }
    
    // Save high scores
    if (!saveHighScores()) {
        success = false;
    }
    
    // Save all profiles
    for (auto& profile : profiles) {
        if (!profile.second->save()) {
            success = false;
        }
    }
    
    return success;
}

bool PersistenceManager::loadAll() {
    bool success = true;
    
    // Load settings
    if (!loadSettings()) {
        success = false;
    }
    
    // Load high scores
    if (!loadHighScores()) {
        success = false;
    }
    
    // Load all profiles
    // In a real implementation, you'd scan the profiles directory and load all profiles
    // For now, we'll just try to load a default profile if it exists
    if (!profiles.empty()) {
        for (auto& profile : profiles) {
            if (!profile.second->load()) {
                success = false;
            }
        }
    }
    
    return success;
}

std::string PersistenceManager::generateUniqueId() const {
    // Generate a unique ID based on timestamp
    auto now = std::chrono::system_clock::now();
    auto now_ms = std::chrono::time_point_cast<std::chrono::milliseconds>(now);
    auto epoch = now_ms.time_since_epoch();
    auto value = std::chrono::duration_cast<std::chrono::milliseconds>(epoch);
    return std::to_string(value.count());
}

std::string PersistenceManager::getCurrentDateTime() const {
    // Get current date and time
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

bool PersistenceManager::fileExists(const std::string& path) const {
    #ifdef _WIN32
        struct _stat info;
        return _stat(path.c_str(), &info) == 0;
    #else
        struct stat info;
        return stat(path.c_str(), &info) == 0;
    #endif
}

bool PersistenceManager::deleteFile(const std::string& path) const {
    return std::remove(path.c_str()) == 0;
}

bool PersistenceManager::copyFile(const std::string& src, const std::string& dst) const {
    std::ifstream srcFile(src, std::ios::binary);
    std::ofstream dstFile(dst, std::ios::binary);
    
    if (!srcFile.is_open() || !dstFile.is_open()) {
        return false;
    }
    
    dstFile << srcFile.rdbuf();
    return true;
}