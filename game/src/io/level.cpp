#include "level.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Level implementation
Level::Level() {
    // Initialize default metadata
    metadata.name = "Untitled Level";
    metadata.author = "Unknown";
    metadata.width = 1920;
    metadata.height = 1080;
    metadata.background = "space_grid";
    metadata.difficulty = "normal";
    metadata.version = 1;
}

Level::~Level() {
    cleanup();
}

bool Level::init() {
    // Initialize level
    return true;
}

void Level::cleanup() {
    // Clear all level data
    clear();
}

bool Level::loadFromJSON(const std::string& path) {
    try {
        // Read JSON file
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open level file: " << path << std::endl;
            return false;
        }
        
        json levelData;
        file >> levelData;
        
        // Load metadata
        if (levelData.contains("meta")) {
            const auto& meta = levelData["meta"];
            
            metadata.name = meta.value("name", "Untitled Level");
            metadata.author = meta.value("author", "Unknown");
            metadata.width = meta.value("width", 1920);
            metadata.height = meta.value("height", 1080);
            metadata.background = meta.value("background", "space_grid");
            metadata.difficulty = meta.value("difficulty", "normal");
            metadata.version = meta.value("version", 1);
        }
        
        // Load layers
        layers.clear();
        if (levelData.contains("layers")) {
            for (const auto& layerData : levelData["layers"]) {
                LayerData layer;
                
                layer.name = layerData.value("name", "unnamed");
                layer.parallax = layerData.value("parallax", 1.0f);
                
                // Load entities
                if (layerData.contains("entities")) {
                    for (const auto& entityData : layerData["entities"]) {
                        EntityData entity;
                        
                        entity.id = entityData.value("id", "");
                        entity.type = entityTypeFromName(entityData.value("type", "player"));
                        entity.x = entityData.value("position", json::object()).value("x", 0.0f);
                        entity.y = entityData.value("position", json::object()).value("y", 0.0f);
                        entity.rotation = entityData.value("rotation", 0.0f);
                        entity.scaleX = entityData.value("scale", json::array()).size() > 0 ?
                                       static_cast<float>(entityData["scale"][0]) : 1.0f;
                        entity.scaleY = entityData.value("scale", json::array()).size() > 1 ?
                                       static_cast<float>(entityData["scale"][1]) : 1.0f;
                        
                        // Load properties
                        if (entityData.contains("params")) {
                            const auto& params = entityData["params"];
                            
                            entity.properties.speed = params.value("speed", 100.0f);
                            entity.properties.health = params.value("hp", 100.0f);
                            entity.properties.damage = params.value("damage", 10.0f);
                            entity.properties.fireRate = params.value("fireRate", 1.0f);
                            entity.properties.range = params.value("range", 100.0f);
                            entity.properties.size = params.value("size", 1.0f);
                            
                            // Load custom properties
                            for (auto it = params.begin(); it != params.end(); ++it) {
                                if (it.key() != "speed" && it.key() != "hp" && 
                                    it.key() != "damage" && it.key() != "fireRate" && 
                                    it.key() != "range" && it.key() != "size") {
                                    entity.properties.customProperties[it.key()] = it.value().get<float>();
                                }
                            }
                        }
                        
                        // Load tags
                        if (entityData.contains("tags")) {
                            for (auto it = entityData["tags"].begin(); it != entityData["tags"].end(); ++it) {
                                entity.tags[it.key()] = it.value().get<std::string>();
                            }
                        }
                        
                        layer.entities.push_back(entity);
                    }
                }
                
                layers.push_back(layer);
            }
        }
        
        // Load waves
        waves.clear();
        if (levelData.contains("waves")) {
            for (const auto& waveData : levelData["waves"]) {
                WaveData wave;
                
                wave.time = waveData.value("time", 0.0f);
                
                // Load entity IDs
                if (waveData.contains("entities")) {
                    for (const auto& entityId : waveData["entities"]) {
                        wave.entityIds.push_back(entityId.get<std::string>());
                    }
                }
                
                // Load spawn properties
                if (waveData.contains("spawnProperties")) {
                    for (auto it = waveData["spawnProperties"].begin(); it != waveData["spawnProperties"].end(); ++it) {
                        wave.spawnProperties[it.key()] = it.value().get<float>();
                    }
                }
                
                waves.push_back(wave);
            }
        }
        
        // Build entity map
        entityMap.clear();
        for (auto& layer : layers) {
            for (auto& entity : layer.entities) {
                entityMap[entity.id] = std::make_unique<EntityData>(entity);
            }
        }
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading level: " << e.what() << std::endl;
        return false;
    }
}

bool Level::saveToJSON(const std::string& path) const {
    try {
        json levelData;
        
        // Save metadata
        levelData["meta"] = {
            {"name", metadata.name},
            {"author", metadata.author},
            {"width", metadata.width},
            {"height", metadata.height},
            {"background", metadata.background},
            {"difficulty", metadata.difficulty},
            {"version", metadata.version}
        };
        
        // Save layers
        levelData["layers"] = json::array();
        for (const auto& layer : layers) {
            json layerData;
            
            layerData["name"] = layer.name;
            layerData["parallax"] = layer.parallax;
            
            // Save entities
            layerData["entities"] = json::array();
            for (const auto& entity : layer.entities) {
                json entityData;
                
                entityData["id"] = entity.id;
                entityData["type"] = entityTypeName(entity.type);
                entityData["position"] = {{"x", entity.x}, {"y", entity.y}};
                entityData["rotation"] = entity.rotation;
                entityData["scale"] = {entity.scaleX, entity.scaleY};
                
                // Save properties
                entityData["params"] = {
                    {"speed", entity.properties.speed},
                    {"hp", entity.properties.health},
                    {"damage", entity.properties.damage},
                    {"fireRate", entity.properties.fireRate},
                    {"range", entity.properties.range},
                    {"size", entity.properties.size}
                };
                
                // Save custom properties
                for (const auto& prop : entity.properties.customProperties) {
                    entityData["params"][prop.first] = prop.second;
                }
                
                // Save tags
                if (!entity.tags.empty()) {
                    entityData["tags"] = json::object();
                    for (const auto& tag : entity.tags) {
                        entityData["tags"][tag.first] = tag.second;
                    }
                }
                
                layerData["entities"].push_back(entityData);
            }
            
            levelData["layers"].push_back(layerData);
        }
        
        // Save waves
        levelData["waves"] = json::array();
        for (const auto& wave : waves) {
            json waveData;
            
            waveData["time"] = wave.time;
            
            // Save entity IDs
            waveData["entities"] = json::array();
            for (const auto& entityId : wave.entityIds) {
                waveData["entities"].push_back(entityId);
            }
            
            // Save spawn properties
            if (!wave.spawnProperties.empty()) {
                waveData["spawnProperties"] = json::object();
                for (const auto& prop : wave.spawnProperties) {
                    waveData["spawnProperties"][prop.first] = prop.second;
                }
            }
            
            levelData["waves"].push_back(waveData);
        }
        
        // Write JSON file
        std::ofstream file(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open level file for writing: " << path << std::endl;
            return false;
        }
        
        file << levelData.dump(4); // Pretty print with 4 spaces indentation
        file.close();
        
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error saving level: " << e.what() << std::endl;
        return false;
    }
}

bool Level::validate() const {
    // Validate metadata
    if (metadata.name.empty()) {
        std::cerr << "Level name is empty" << std::endl;
        return false;
    }
    
    if (metadata.width <= 0 || metadata.height <= 0) {
        std::cerr << "Invalid level dimensions: " << metadata.width << "x" << metadata.height << std::endl;
        return false;
    }
    
    // Validate layers
    for (const auto& layer : layers) {
        if (!validateLayer(layer)) {
            return false;
        }
    }
    
    // Validate waves
    for (const auto& wave : waves) {
        if (!validateWave(wave)) {
            return false;
        }
    }
    
    return true;
}

void Level::setMetadata(const LevelMetadata& metadata) {
    this->metadata = metadata;
}

void Level::addLayer(const LayerData& layer) {
    layers.push_back(layer);
    
    // Add entities to entity map
    for (auto& entity : layer.entities) {
        entityMap[entity.id] = std::make_unique<EntityData>(entity);
    }
}

void Level::removeLayer(const std::string& name) {
    auto it = std::find_if(layers.begin(), layers.end(), 
        [&name](const LayerData& layer) {
            return layer.name == name;
        });
    
    if (it != layers.end()) {
        // Remove entities from entity map
        for (const auto& entity : it->entities) {
            entityMap.erase(entity.id);
        }
        
        layers.erase(it);
    }
}

LayerData* Level::getLayer(const std::string& name) {
    auto it = std::find_if(layers.begin(), layers.end(), 
        [&name](const LayerData& layer) {
            return layer.name == name;
        });
    
    return it != layers.end() ? &(*it) : nullptr;
}

std::string Level::addEntity(const EntityData& entity) {
    // Generate unique ID if not provided
    std::string id = entity.id;
    if (id.empty()) {
        id = entityTypeName(entity.type) + "_" + std::to_string(entityMap.size() + 1);
    }
    
    // Check if ID already exists
    if (entityMap.find(id) != entityMap.end()) {
        std::cerr << "Entity ID already exists: " << id << std::endl;
        return "";
    }
    
    // Add entity to entity map
    entityMap[id] = std::make_unique<EntityData>(entity);
    
    // Add entity to first layer (or create one if no layers exist)
    if (layers.empty()) {
        layers.push_back(LayerData());
        layers.back().name = "default";
    }
    
    layers.front().entities.push_back(entity);
    layers.front().entities.back().id = id;
    
    return id;
}

void Level::removeEntity(const std::string& id) {
    // Remove from entity map
    entityMap.erase(id);
    
    // Remove from layers
    for (auto& layer : layers) {
        auto it = std::remove_if(layer.entities.begin(), layer.entities.end(),
            [&id](const EntityData& entity) {
                return entity.id == id;
            });
        
        if (it != layer.entities.end()) {
            layer.entities.erase(it);
            break;
        }
    }
}

EntityData* Level::getEntity(const std::string& id) {
    auto it = entityMap.find(id);
    return it != entityMap.end() ? it->second.get() : nullptr;
}

void Level::addWave(const WaveData& wave) {
    waves.push_back(wave);
}

void Level::removeWave(size_t index) {
    if (index < waves.size()) {
        waves.erase(waves.begin() + index);
    }
}

WaveData* Level::getWave(size_t index) {
    return index < waves.size() ? &waves[index] : nullptr;
}

std::string Level::entityTypeName(EntityType type) {
    switch (type) {
        case ENTITY_PLAYER: return "player";
        case ENEMY_BASIC: return "enemy_basic";
        case ENEMY_FAST: return "enemy_fast";
        case ENEMY_HEAVY: return "enemy_heavy";
        case ENEMY_SNIPER: return "enemy_sniper";
        case ENEMY_WAVE: return "enemy_wave";
        case POWERUP_SPEED: return "powerup_speed";
        case POWERUP_HEALTH: return "powerup_health";
        case POWERUP_WEAPON: return "powerup_weapon";
        case POWERUP_SHIELD: return "powerup_shield";
        case HAZARD_OBSTACLE: return "hazard_obstacle";
        case HAZARD_LASER: return "hazard_laser";
        case SPAWN_POINT: return "spawn_point";
        case CHECKPOINT: return "checkpoint";
        default: return "unknown";
    }
}

EntityType Level::entityTypeFromName(const std::string& name) {
    if (name == "player") return ENTITY_PLAYER;
    if (name == "enemy_basic") return ENEMY_BASIC;
    if (name == "enemy_fast") return ENEMY_FAST;
    if (name == "enemy_heavy") return ENEMY_HEAVY;
    if (name == "enemy_sniper") return ENEMY_SNIPER;
    if (name == "enemy_wave") return ENEMY_WAVE;
    if (name == "powerup_speed") return POWERUP_SPEED;
    if (name == "powerup_health") return POWERUP_HEALTH;
    if (name == "powerup_weapon") return POWERUP_WEAPON;
    if (name == "powerup_shield") return POWERUP_SHIELD;
    if (name == "hazard_obstacle") return HAZARD_OBSTACLE;
    if (name == "hazard_laser") return HAZARD_LASER;
    if (name == "spawn_point") return SPAWN_POINT;
    if (name == "checkpoint") return CHECKPOINT;
    
    return ENTITY_PLAYER; // Default to player
}

EntityData Level::createPlayerEntity(float x, float y) {
    EntityData entity;
    entity.id = "player";
    entity.type = ENTITY_PLAYER;
    entity.x = x;
    entity.y = y;
    entity.properties.health = 100.0f;
    entity.properties.speed = 200.0f;
    entity.properties.size = 1.0f;
    return entity;
}

EntityData Level::createEnemyEntity(EntityType type, float x, float y) {
    EntityData entity;
    entity.id = entityTypeName(type) + "_" + std::to_string(0); // Temporary ID, will be updated when added to level
    entity.type = type;
    entity.x = x;
    entity.y = y;
    
    // Set default properties based on type
    switch (type) {
        case ENEMY_BASIC:
            entity.properties.health = 20.0f;
            entity.properties.speed = 100.0f;
            entity.properties.damage = 10.0f;
            entity.properties.size = 0.8f;
            break;
        case ENEMY_FAST:
            entity.properties.health = 10.0f;
            entity.properties.speed = 200.0f;
            entity.properties.damage = 5.0f;
            entity.properties.size = 0.6f;
            break;
        case ENEMY_HEAVY:
            entity.properties.health = 50.0f;
            entity.properties.speed = 50.0f;
            entity.properties.damage = 20.0f;
            entity.properties.size = 1.2f;
            break;
        case ENEMY_SNIPER:
            entity.properties.health = 15.0f;
            entity.properties.speed = 80.0f;
            entity.properties.damage = 25.0f;
            entity.properties.range = 300.0f;
            entity.properties.size = 0.7f;
            break;
        case ENEMY_WAVE:
            entity.properties.health = 30.0f;
            entity.properties.speed = 150.0f;
            entity.properties.damage = 15.0f;
            entity.properties.size = 1.0f;
            break;
        default:
            entity.properties.health = 20.0f;
            entity.properties.speed = 100.0f;
            entity.properties.damage = 10.0f;
            entity.properties.size = 1.0f;
            break;
    }
    
    return entity;
}

EntityData Level::createPowerupEntity(EntityType type, float x, float y) {
    EntityData entity;
    entity.id = entityTypeName(type) + "_" + std::to_string(0); // Temporary ID, will be updated when added to level
    entity.type = type;
    entity.x = x;
    entity.y = y;
    entity.properties.size = 0.8f;
    
    // Set default properties based on type
    switch (type) {
        case POWERUP_SPEED:
            entity.properties.speed = 1.5f; // Speed multiplier
            break;
        case POWERUP_HEALTH:
            entity.properties.health = 25.0f; // Health restore amount
            break;
        case POWERUP_WEAPON:
            entity.properties.damage = 1.5f; // Damage multiplier
            entity.properties.fireRate = 0.5f; // Fire rate multiplier
            break;
        case POWERUP_SHIELD:
            entity.properties.health = 50.0f; // Shield amount
            break;
        default:
            break;
    }
    
    return entity;
}

EntityData Level::createHazardEntity(EntityType type, float x, float y) {
    EntityData entity;
    entity.id = entityTypeName(type) + "_" + std::to_string(0); // Temporary ID, will be updated when added to level
    entity.type = type;
    entity.x = x;
    entity.y = y;
    
    // Set default properties based on type
    switch (type) {
        case HAZARD_OBSTACLE:
            entity.properties.health = 1000.0f; // Indestructible
            entity.properties.damage = 30.0f;
            entity.properties.size = 1.5f;
            break;
        case HAZARD_LASER:
            entity.properties.health = 1000.0f; // Indestructible
            entity.properties.damage = 50.0f;
            entity.properties.size = 0.2f; // Thin laser
            break;
        default:
            entity.properties.health = 1000.0f;
            entity.properties.damage = 20.0f;
            entity.properties.size = 1.0f;
            break;
    }
    
    return entity;
}

EntityData Level::createSpawnPointEntity(float x, float y, float spawnRate, const std::string& enemyType) {
    EntityData entity;
    entity.id = "spawn_point_" + std::to_string(0); // Temporary ID, will be updated when added to level
    entity.type = SPAWN_POINT;
    entity.x = x;
    entity.y = y;
    entity.properties.speed = spawnRate;
    entity.properties.customProperties["enemy_type"] = entityTypeFromName(enemyType);
    entity.properties.size = 1.0f;
    return entity;
}

EntityData Level::createCheckpointEntity(float x, float y) {
    EntityData entity;
    entity.id = "checkpoint_" + std::to_string(0); // Temporary ID, will be updated when added to level
    entity.type = CHECKPOINT;
    entity.x = x;
    entity.y = y;
    entity.properties.size = 1.0f;
    return entity;
}

bool Level::validateEntity(const EntityData& entity) const {
    // Check if entity has valid type
    if (entity.type < 0 || entity.type >= ENTITY_COUNT) {
        std::cerr << "Invalid entity type: " << entity.type << std::endl;
        return false;
    }
    
    // Check if entity has valid position
    if (entity.x < 0 || entity.x > metadata.width || 
        entity.y < 0 || entity.y > metadata.height) {
        std::cerr << "Entity position out of bounds: (" << entity.x << ", " << entity.y << ")" << std::endl;
        return false;
    }
    
    // Check if entity has valid scale
    if (entity.scaleX <= 0 || entity.scaleY <= 0) {
        std::cerr << "Invalid entity scale: (" << entity.scaleX << ", " << entity.scaleY << ")" << std::endl;
        return false;
    }
    
    // Check if entity has valid properties
    if (entity.properties.health <= 0) {
        std::cerr << "Invalid entity health: " << entity.properties.health << std::endl;
        return false;
    }
    
    if (entity.properties.speed <= 0) {
        std::cerr << "Invalid entity speed: " << entity.properties.speed << std::endl;
        return false;
    }
    
    if (entity.properties.damage < 0) {
        std::cerr << "Invalid entity damage: " << entity.properties.damage << std::endl;
        return false;
    }
    
    if (entity.properties.fireRate <= 0) {
        std::cerr << "Invalid entity fire rate: " << entity.properties.fireRate << std::endl;
        return false;
    }
    
    if (entity.properties.range < 0) {
        std::cerr << "Invalid entity range: " << entity.properties.range << std::endl;
        return false;
    }
    
    if (entity.properties.size <= 0) {
        std::cerr << "Invalid entity size: " << entity.properties.size << std::endl;
        return false;
    }
    
    return true;
}

bool Level::validateLayer(const LayerData& layer) const {
    // Check if layer has valid name
    if (layer.name.empty()) {
        std::cerr << "Layer name is empty" << std::endl;
        return false;
    }
    
    // Check if layer has valid parallax
    if (layer.parallax <= 0) {
        std::cerr << "Invalid layer parallax: " << layer.parallax << std::endl;
        return false;
    }
    
    // Validate all entities in layer
    for (const auto& entity : layer.entities) {
        if (!validateEntity(entity)) {
            return false;
        }
    }
    
    return true;
}

bool Level::validateWave(const WaveData& wave) const {
    // Check if wave has valid time
    if (wave.time < 0) {
        std::cerr << "Invalid wave time: " << wave.time << std::endl;
        return false;
    }
    
    // Check if wave has valid entity IDs
    for (const auto& entityId : wave.entityIds) {
        if (entityMap.find(entityId) == entityMap.end()) {
            std::cerr << "Wave references non-existent entity: " << entityId << std::endl;
            return false;
        }
    }
    
    return true;
}

void Level::clear() {
    metadata = LevelMetadata();
    layers.clear();
    waves.clear();
    entityMap.clear();
}

bool Level::isEmpty() const {
    return layers.empty() || 
           (layers.size() == 1 && layers[0].entities.empty()) && 
           waves.empty();
}

size_t Level::getEntityCount() const {
    size_t count = 0;
    for (const auto& layer : layers) {
        count += layer.entities.size();
    }
    return count;
}

size_t Level::getLayerCount() const {
    return layers.size();
}

size_t Level::getWaveCount() const {
    return waves.size();
}

void Level::setResourceManager(std::shared_ptr<ResourceManager> resourceManager) {
    this->resourceManager = resourceManager;
}

EntityData Level::deserializeEntity(const std::map<std::string, std::string>& data) {
    EntityData entity;
    
    // Deserialize basic properties
    auto it = data.find("id");
    if (it != data.end()) {
        entity.id = it->second;
    }
    
    it = data.find("type");
    if (it != data.end()) {
        entity.type = entityTypeFromName(it->second);
    }
    
    it = data.find("x");
    if (it != data.end()) {
        entity.x = std::stof(it->second);
    }
    
    it = data.find("y");
    if (it != data.end()) {
        entity.y = std::stof(it->second);
    }
    
    it = data.find("rotation");
    if (it != data.end()) {
        entity.rotation = std::stof(it->second);
    }
    
    it = data.find("scaleX");
    if (it != data.end()) {
        entity.scaleX = std::stof(it->second);
    }
    
    it = data.find("scaleY");
    if (it != data.end()) {
        entity.scaleY = std::stof(it->second);
    }
    
    // Deserialize properties
    it = data.find("speed");
    if (it != data.end()) {
        entity.properties.speed = std::stof(it->second);
    }
    
    it = data.find("health");
    if (it != data.end()) {
        entity.properties.health = std::stof(it->second);
    }
    
    it = data.find("damage");
    if (it != data.end()) {
        entity.properties.damage = std::stof(it->second);
    }
    
    it = data.find("fireRate");
    if (it != data.end()) {
        entity.properties.fireRate = std::stof(it->second);
    }
    
    it = data.find("range");
    if (it != data.end()) {
        entity.properties.range = std::stof(it->second);
    }
    
    it = data.find("size");
    if (it != data.end()) {
        entity.properties.size = std::stof(it->second);
    }
    
    return entity;
}

std::map<std::string, std::string> Level::serializeEntity(const EntityData& entity) {
    std::map<std::string, std::string> data;
    
    // Serialize basic properties
    data["id"] = entity.id;
    data["type"] = entityTypeName(entity.type);
    data["x"] = std::to_string(entity.x);
    data["y"] = std::to_string(entity.y);
    data["rotation"] = std::to_string(entity.rotation);
    data["scaleX"] = std::to_string(entity.scaleX);
    data["scaleY"] = std::to_string(entity.scaleY);
    
    // Serialize properties
    data["speed"] = std::to_string(entity.properties.speed);
    data["health"] = std::to_string(entity.properties.health);
    data["damage"] = std::to_string(entity.properties.damage);
    data["fireRate"] = std::to_string(entity.properties.fireRate);
    data["range"] = std::to_string(entity.properties.range);
    data["size"] = std::to_string(entity.properties.size);
    
    // Serialize custom properties
    for (const auto& prop : entity.properties.customProperties) {
        data["custom_" + prop.first] = std::to_string(prop.second);
    }
    
    return data;
}

LayerData Level::deserializeLayer(const std::map<std::string, std::string>& data) {
    LayerData layer;
    
    // Deserialize basic properties
    auto it = data.find("name");
    if (it != data.end()) {
        layer.name = it->second;
    }
    
    it = data.find("parallax");
    if (it != data.end()) {
        layer.parallax = std::stof(it->second);
    }
    
    return layer;
}

std::map<std::string, std::string> Level::serializeLayer(const LayerData& layer) {
    std::map<std::string, std::string> data;
    
    // Serialize basic properties
    data["name"] = layer.name;
    data["parallax"] = std::to_string(layer.parallax);
    
    return data;
}

WaveData Level::deserializeWave(const std::map<std::string, std::string>& data) {
    WaveData wave;
    
    // Deserialize basic properties
    auto it = data.find("time");
    if (it != data.end()) {
        wave.time = std::stof(it->second);
    }
    
    return wave;
}

std::map<std::string, std::string> Level::serializeWave(const WaveData& wave) {
    std::map<std::string, std::string> data;
    
    // Serialize basic properties
    data["time"] = std::to_string(wave.time);
    
    return data;
}

LevelMetadata Level::deserializeMetadata(const std::map<std::string, std::string>& data) {
    LevelMetadata metadata;
    
    // Deserialize properties
    auto it = data.find("name");
    if (it != data.end()) {
        metadata.name = it->second;
    }
    
    it = data.find("author");
    if (it != data.end()) {
        metadata.author = it->second;
    }
    
    it = data.find("width");
    if (it != data.end()) {
        metadata.width = std::stoi(it->second);
    }
    
    it = data.find("height");
    if (it != data.end()) {
        metadata.height = std::stoi(it->second);
    }
    
    it = data.find("background");
    if (it != data.end()) {
        metadata.background = it->second;
    }
    
    it = data.find("difficulty");
    if (it != data.end()) {
        metadata.difficulty = it->second;
    }
    
    it = data.find("version");
    if (it != data.end()) {
        metadata.version = std::stoi(it->second);
    }
    
    return metadata;
}

std::map<std::string, std::string> Level::serializeMetadata(const LevelMetadata& metadata) {
    std::map<std::string, std::string> data;
    
    // Serialize properties
    data["name"] = metadata.name;
    data["author"] = metadata.author;
    data["width"] = std::to_string(metadata.width);
    data["height"] = std::to_string(metadata.height);
    data["background"] = metadata.background;
    data["difficulty"] = metadata.difficulty;
    data["version"] = std::to_string(metadata.version);
    
    return data;
}