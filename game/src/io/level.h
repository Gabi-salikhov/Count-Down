#ifndef LEVEL_H
#define LEVEL_H

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <SDL2/SDL.h>
#include "../core/resourcemanager.h"

// Forward declarations
class Entity;

// Entity types
enum EntityType {
    ENTITY_PLAYER,
    ENEMY_BASIC,
    ENEMY_FAST,
    ENEMY_HEAVY,
    ENEMY_SNIPER,
    ENEMY_WAVE,
    POWERUP_SPEED,
    POWERUP_HEALTH,
    POWERUP_WEAPON,
    POWERUP_SHIELD,
    HAZARD_OBSTACLE,
    HAZARD_LASER,
    SPAWN_POINT,
    CHECKPOINT,
    ENTITY_COUNT
};

// Entity properties
struct EntityProperties {
    float speed;
    float health;
    float damage;
    float fireRate;
    float range;
    float size;
    float rotation;
    float scale;
    std::map<std::string, float> customProperties;
    
    EntityProperties() : speed(100.0f), health(100.0f), damage(10.0f), 
                        fireRate(1.0f), range(100.0f), size(1.0f), 
                        rotation(0.0f), scale(1.0f) {}
};

// Entity data
struct EntityData {
    std::string id;
    EntityType type;
    float x;
    float y;
    float rotation;
    float scaleX;
    float scaleY;
    EntityProperties properties;
    std::map<std::string, std::string> tags;
    
    EntityData() : type(ENTITY_PLAYER), x(0), y(0), rotation(0), 
                   scaleX(1), scaleY(1) {}
};

// Layer data
struct LayerData {
    std::string name;
    float parallax;
    std::vector<EntityData> entities;
    
    LayerData() : parallax(1.0f) {}
};

// Wave data
struct WaveData {
    float time;
    std::vector<std::string> entityIds;
    std::map<std::string, float> spawnProperties;
    
    WaveData() : time(0.0f) {}
};

// Level metadata
struct LevelMetadata {
    std::string name;
    std::string author;
    int width;
    int height;
    std::string background;
    std::string difficulty;
    int version;
    
    LevelMetadata() : width(1920), height(1080), difficulty("normal"), version(1) {}
};

// Level class
class Level {
private:
    // Level data
    LevelMetadata metadata;
    std::vector<LayerData> layers;
    std::vector<WaveData> waves;
    
    // Entity management
    std::map<std::string, std::unique_ptr<EntityData>> entityMap;
    
    // Resource references
    std::shared_ptr<ResourceManager> resourceManager;
    
public:
    Level();
    ~Level();
    
    // Core methods
    bool init();
    void cleanup();
    
    // Level management
    bool loadFromJSON(const std::string& path);
    bool saveToJSON(const std::string& path) const;
    bool validate() const;
    
    // Metadata management
    void setMetadata(const LevelMetadata& metadata);
    const LevelMetadata& getMetadata() const { return metadata; }
    
    // Layer management
    void addLayer(const LayerData& layer);
    void removeLayer(const std::string& name);
    LayerData* getLayer(const std::string& name);
    const std::vector<LayerData>& getLayers() const { return layers; }
    
    // Entity management
    std::string addEntity(const EntityData& entity);
    void removeEntity(const std::string& id);
    EntityData* getEntity(const std::string& id);
    const std::map<std::string, std::unique_ptr<EntityData>>& getEntities() const { return entityMap; }
    
    // Wave management
    void addWave(const WaveData& wave);
    void removeWave(size_t index);
    WaveData* getWave(size_t index);
    const std::vector<WaveData>& getWaves() const { return waves; }
    
    // Entity type helpers
    static std::string entityTypeName(EntityType type);
    static EntityType entityTypeFromName(const std::string& name);
    
    // Entity creation helpers
    static EntityData createPlayerEntity(float x, float y);
    static EntityData createEnemyEntity(EntityType type, float x, float y);
    static EntityData createPowerupEntity(EntityType type, float x, float y);
    static EntityData createHazardEntity(EntityType type, float x, float y);
    static EntityData createSpawnPointEntity(float x, float y, float spawnRate, const std::string& enemyType);
    static EntityData createCheckpointEntity(float x, float y);
    
    // Validation helpers
    bool validateEntity(const EntityData& entity) const;
    bool validateLayer(const LayerData& layer) const;
    bool validateWave(const WaveData& wave) const;
    
    // Utility methods
    void clear();
    bool isEmpty() const;
    size_t getEntityCount() const;
    size_t getLayerCount() const;
    size_t getWaveCount() const;
    
    // Resource management
    void setResourceManager(std::shared_ptr<ResourceManager> resourceManager);
    std::shared_ptr<ResourceManager> getResourceManager() const { return resourceManager; }
    
    // Serialization helpers
    static EntityData deserializeEntity(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeEntity(const EntityData& entity);
    
    static LayerData deserializeLayer(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeLayer(const LayerData& layer);
    
    static WaveData deserializeWave(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeWave(const WaveData& wave);
    
    static LevelMetadata deserializeMetadata(const std::map<std::string, std::string>& data);
    static std::map<std::string, std::string> serializeMetadata(const LevelMetadata& metadata);
};

#endif // LEVEL_H