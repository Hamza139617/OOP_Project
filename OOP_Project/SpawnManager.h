#pragma once
#include <cstdlib>
#include <optional>
#include <random>
#include "LevelManager.h"

// Forward declarations to avoid circular includes in headers.
class EntityManager;
class Level;
class InteractableObject;

class SpawnManager {
private:
    EntityManager* em;
    Level* lvl;
    std::optional<std::mt19937> trialRandom;
public:
    SpawnManager();
    void init(EntityManager* entityManager, Level* level);
    void seedTrial(unsigned seed) { trialRandom.emplace(seed); }
    void populate(int lvlIdx);
};
