#include "SpawnManager.h"
#include "Enemy.h"
#include "Vehicle.h"
#include "InteractableObject.h"
#include "Entity.h"

SpawnManager::SpawnManager() : em(nullptr), lvl(nullptr) {}

void SpawnManager::init(EntityManager* entityManager, Level* level) {
    em = entityManager;
    lvl = level;
}

void SpawnManager::populate(int lvlIdx) {
    if (!em || !lvl) return;
    if (lvl->isBossLvl) {
        auto* boss = new Iron();
        boss->setHealth(10000);
        boss->placeOnTerrain(*lvl, (lvl->width - 16) * BLOCK_SIZE);
        em->add(boss);
        return;
    }

    int ae = lvl->aerialEnd;
    int pe = lvl->plainsEnd;
    int tw = lvl->width;
    int ib = lvl->infantryBatches;
    int ub = lvl->undeadBatches;
    int alb = lvl->alienBatches;
    int bc = lvl->bradleyCount;

    // simple placements -- use specific classes directly
    // 
    // // TI IS GOING TO BE FOR THE GENERATING PAR T LIKE THE creating part
    // 
    // 
    // place rebels it  is like for the placing of the things 
    for (int b = 0; b < ib; ++b) {
        int start = (b * (tw / ib)) % tw;
        int c = start;
        rebelSoldier* r = new rebelSoldier();
        r->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(r);
    }

    // place some shielded over here 
    for (int b = 0; b < ib; ++b) {
        int start = ((b+1) * (tw / ib)) % tw;
        int c = start;
        shieldedSoldier* s = new shieldedSoldier();
        s->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(s);
    }

    // place bazooka
    for (int b = 0; b < ib; ++b) {
        int start = ((b+2) * (tw / ib)) % tw;
        int c = start;
        bazookaSoldier* z = new bazookaSoldier();
        z->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(z);
    }

    // place zombies
    for (int b = 0; b < ub; ++b) {
        int start = ((b*3) * (tw / ub)) % tw;
        int c = start;
        Zombie* z = new Zombie();
        z->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(z);
    }

    // place martians
    for (int b = 0; b < alb; ++b) {
        int start = ((b*5) * (tw / (alb>0?alb:1))) % tw;
        int c = start;
        Martian* m = new Martian();
        m->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(m);
    }

    // place bradley
    if (bc > 0) {
        int c = ae;
        Bradley* b = new Bradley();
        b->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        b->setActive(true);
        em->add(b);
    }

    // place POWs
    for (int i = 0; i < lvl->powPerBiome; ++i) {
        int c = ae + i;
        Pow* p = new Pow();
        p->placeOnTerrain(*lvl, c * BLOCK_SIZE);
        em->add(p);
    }

    // supplies
    int c1 = ae / 2;
    int c2 = ae + (pe - ae) / 2;
    int c3 = pe + (tw - pe) / 2;
     // this over here is the main place where all supply boxes are created
    for (int col : {c1, c2, c3}) {
        const int roll = trialRandom ? std::uniform_int_distribution<int>(0, 499)(*trialRandom) : std::rand() % 500;
        Supply* supply = new Supply(0, 0, roll);
        supply->placeOnTerrain(*lvl, col * BLOCK_SIZE);
        em->add(supply);
    }
}
