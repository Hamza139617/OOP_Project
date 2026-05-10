#pragma once
#include <cstdlib>
#include "LevelManager.h"

// Forward declarations to avoid circular includes in headers.
class EntityManager;
class Level;
class InteractableObject;

class SpawnManager {
private:
    EntityManager* em;
    Level* lvl;
public:
    SpawnManager();
    void init(EntityManager* entityManager, Level* level);
    void populate(int lvlIdx);
};
