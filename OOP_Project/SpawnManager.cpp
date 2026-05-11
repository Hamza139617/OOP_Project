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

static int randRangeImpl(int lo, int hi) {
    if (lo >= hi) return lo;
    return lo + rand() % (hi - lo + 1);
}

static int clampImpl(Level* lvl, int col) {
    if (!lvl) return 0;
    if (col < 0) return 0;
    if (col >= lvl->width) return lvl->width - 2;
    return col;
}

static int spawnYImpl(Level* lvl, int col, int entityH) {
    if (!lvl || !lvl->terrainHeight) return 200;
    if (col < 0) col = 0;
    if (col >= lvl->width) col = lvl->width - 1;
    int y = (int)lvl->terrainHeight[col] - entityH;
    if (y < 0) y = 0;
    return y;
}

void SpawnManager::populate(int lvlIdx) {
    if (!em || !lvl || lvl->isBossLvl) return;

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
        int c = clampImpl(lvl, start);
        rebelSoldier* r = new rebelSoldier();
        r->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 80));
        em->add(r);
    }

    // place some shielded over here 
    for (int b = 0; b < ib; ++b) {
        int start = ((b+1) * (tw / ib)) % tw;
        int c = clampImpl(lvl, start);
        shieldedSoldier* s = new shieldedSoldier();
        s->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 80));
        em->add(s);
    }

    // place bazooka
    for (int b = 0; b < ib; ++b) {
        int start = ((b+2) * (tw / ib)) % tw;
        int c = clampImpl(lvl, start);
        bazookaSoldier* z = new bazookaSoldier();
        z->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 80));
        em->add(z);
    }

    // place zombies
    for (int b = 0; b < ub; ++b) {
        int start = ((b*3) * (tw / ub)) % tw;
        int c = clampImpl(lvl, start);
        Zombie* z = new Zombie();
        z->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 80));
        em->add(z);
    }

    // place martians
    for (int b = 0; b < alb; ++b) {
        int start = ((b*5) * (tw / (alb>0?alb:1))) % tw;
        int c = clampImpl(lvl, start);
        Martian* m = new Martian();
        m->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 80));
        em->add(m);
    }

    // place bradley
    if (bc > 0) {
        int c = clampImpl(lvl, ae);
        Bradley* b = new Bradley();
        b->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 130));
        b->setActive(true);
        em->add(b);
    }

    // place POWs
    for (int i = 0; i < lvl->powPerBiome; ++i) {
        int c = clampImpl(lvl, ae + i);
        Pow* p = new Pow();
        p->setPos(c * BLOCK_SIZE, spawnYImpl(lvl, c, 60));
        em->add(p);
    }

    // supplies
    int c1 = ae / 2;
    int c2 = ae + (pe - ae) / 2;
    int c3 = pe + (tw - pe) / 2;
     // this over here is the main place where all supply boxes are created
    Supply* s1 = new Supply(clampImpl(lvl, c1) * BLOCK_SIZE, spawnYImpl(lvl, c1, 40));
    Supply* s2 = new Supply(clampImpl(lvl, c2) * BLOCK_SIZE, spawnYImpl(lvl, c2, 40));
    Supply* s3 = new Supply(clampImpl(lvl, c3) * BLOCK_SIZE, spawnYImpl(lvl, c3, 40));
    em->add(s1);
    em->add(s2);
    em->add(s3);
}
