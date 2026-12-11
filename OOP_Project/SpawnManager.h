#pragma once
#include <cstdlib>
#include <optional>
#include <array>
#include <string>
class Entity;
#include <random>
#include "LevelManager.h"

// Forward declarations to avoid circular includes in headers.
class EntityManager;
class Level;
class InteractableObject;

class SpawnManager
{
    friend class MissionArchive;

  private:
    EntityManager *em;
    Level *lvl;
    std::optional<std::minstd_rand> trialRandom;

  public:
    SpawnManager();
    void init(EntityManager *entityManager, Level *level);
    void seedTrial(unsigned seed)
    {
        trialRandom.emplace(seed);
    }
    void populate(int lvlIdx);
    void update(float dt, int playerX);
    bool campaignQuota() const;
    bool bossCleared() const
    {
        return phase == 5;
    }
    int patrolDirection(int playerX, int cameraX) const;
    std::string objective(int direction = 0) const;
    void renderMerge(int cameraX, int cameraY) const;
    bool wavesRemaining() const
    {
        return nextArrival < arrivals.size();
    }
    struct Arrival
    {
        int kind, x;
        bool parachute;
    };
    void parkVehicles(int startX);
    void adapt(int prediction, int current, bool low, int threat, bool disrupt)
    {
        predicted = prediction;
        observedState = current;
        lowerReward = low;
        rememberedType = threat;
        deathPressure = threat >= 0;
        disruption = disrupt;
    }

  private:
    std::vector<Arrival> arrivals;
    size_t nextArrival = 0;
    bool planning = false;
    float vehicleClock = 18, arrivalClock = 6;
    int patrolArrivals = 0, minionsPending = 0, minionKind = 25;
    void planCampaignPatrol(int playerX);
    int nextVehicle = 0;
    int mergeX = 0, mergeY = 0, rememberedType = -1;
    int predicted = 0, observedState = -1, avoidedState = -1;
    std::array<float, 5> bossOccupancy{};
    bool lowerReward = false, deathPressure = false, disruption = false;
    float bossTime = 0;
    int phase = 0, form = 0, wave = 0, campaignWave = 0;
    float spawnClock = 0, formClock = 0, retreatDistance = 0, mergeClock = 0;
    bool waveAlive = false;
    std::array<int, 3> bossHP{15, 15, 15};
    int roll(int limit);
    Entity *makeEntity(int kind, int px);
    Entity *spawn(int type, int pixelX, bool para = false, bool minion = false);
    void updateBoss(float dt, int playerX);
};
