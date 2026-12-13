#include <limits>
#include "SpawnManager.h"
#include "Enemy.h"
#include "Wingman.h"
#include "GameTextures.h"
#include "Renderer.h"
#include "Vehicle.h"
#include "InteractableObject.h"
#include <algorithm>
#include <cmath>

SpawnManager::SpawnManager() : em(nullptr), lvl(nullptr) {}
void SpawnManager::init(EntityManager *manager, Level *level)
{
    em = manager;
    lvl = level;
}
int SpawnManager::roll(int limit)
{
    return trialRandom ? int((*trialRandom)() % limit) : std::rand() % limit;
}

Entity *SpawnManager::makeEntity(int kind, int px)
{
    Entity *e = nullptr;
    switch (kind)
    {
    case 90:
    case 91:
        e = new Wingman(kind == 91);
        break;
    case 33:
    case 34:
        e = new FactoryRobot(kind == 33);
        break;
    case 25:
        e = new rebelSoldier();
        break;
    case 26:
        e = new shieldedSoldier();
        break;
    case 27:
        e = new bazookaSoldier();
        break;
    case 31:
        e = new Grenadier();
        break;
    case 28:
        e = new Zombie();
        break;
    case 29:
        e = new Martian();
        break;
    case 30:
        e = new Mummy();
        break;
    case 70:
        e = new Bradley();
        break;
    case 71:
        e = new FlyingTara();
        break;
    case 72:
        e = new EnemySub();
        break;
    case 80:
        e = new Iron();
        break;
    case 81:
        e = new Hairbuster();
        break;
    case 82:
        e = new SeaSatan();
        break;
    case 60:
        e = new MetalSlug();
        break;
    case 61:
        e = new slugFlyer();
        break;
    case 62:
        e = new Mariner();
        break;
    case 63:
        e = new Amphibious();
        break;
    case 299:
        e = new Pow();
        break;
    case 300:
        e = new Supply(px, 0, roll(500));
        break;
    default:
        return nullptr;
    }
    return e;
}

Entity *SpawnManager::spawn(int kind, int px, bool para, bool isMinion)
{
    if (planning && ((kind >= 25 && kind <= 34) || (kind >= 70 && kind <= 72)))
    {
        arrivals.push_back({kind, px, para});
        return nullptr;
    }
    Entity *e = makeEntity(kind, px);
    if (!e)
        return nullptr;
    e->placeOnTerrain(*lvl, px);
    if (para || kind == 33 || kind == 29 || kind == 71 || kind == 81 || kind == 61)
        e->tryPlace(*lvl, px, 64);
    e->parachute = e->landedPara = para;
    e->minion = isMinion;
    e->attackWait = 1.f + roll(120) / 60.f;
    em->add(e);
    return e;
}

void SpawnManager::parkVehicles(int start)
{
    spawn(60, start);
    spawn(61, start - 120);
    const int coast = lvl->generator ? start + 1250 : (lvl->plainsEnd + 3) * BLOCK_SIZE;
    spawn(62, coast);
    spawn(63, start + 300);
}

void SpawnManager::populate(int index)
{
    if (!em || !lvl)
        return;
    arrivals.clear();
    nextArrival = 0;
    arrivalClock = 6;
    patrolArrivals = minionsPending = campaignWave = 0;
    vehicleClock = 18;
    nextVehicle = 0;
    bossTime = 0;
    spawnClock = 8;
    phase = lvl->isBossLvl ? 1 : 0;
    wave = 0;
    waveAlive = false;
    bossHP = {15, 15, 15};
    formClock = 12;
    retreatDistance = 0;
    mergeClock = 0;
    bossOccupancy.fill(0);
    avoidedState = -1;
    if (phase)
    {
        spawn(80, 36 * BLOCK_SIZE);
        return;
    }
    if (lvl->generator)
    {
        spawn(299, 960);
        spawn(300, 800);
        return;
    }
    // Place every survival batch from the level index and its biome boundaries.
    const int ae = lvl->aerialEnd, pe = lvl->plainsEnd, w = lvl->width;
    auto batch = [&](int kind, int count, int begin, int end, int b, int batches, bool aerial = false)
    {
        int center = begin + (end - begin) * (2 * b + 1) / (2 * batches);
        for (int i = 0; i < count; ++i)
            spawn(kind, (std::clamp(center + i, begin, end - 1)) * BLOCK_SIZE + (i % 2) * 6, aerial);
    };
    planning = true;
    const int infantry[] = {25, 26, 27, 31};
    for (int k = 0; k < 4; ++k)
        for (int b = 0; b < lvl->infantryBatches; ++b)
        {
            const int segment = (k + b) % 3, bounds[] = {8, ae, pe, w - 3};
            batch(infantry[k], k == 0 ? 2 + (b + index) % 3 : 1 + (b + k) % 2, bounds[segment],
                  bounds[segment + 1], b, lvl->infantryBatches);
        }
    for (int b = 0; b < lvl->aerialBatches; ++b)
    {
        for (int k = 0; k < 4; ++k)
            batch(infantry[k], k == 0 ? 2 + b % 3 : 1 + b % 2, 8, ae, b * 4 + k, lvl->aerialBatches * 4, true);
        batch(29, 1, 8, ae, b, lvl->alienBatches);
    }
    for (int b = 0; b < lvl->undeadBatches; ++b)
    {
        batch(30, 1, ae, pe, b, lvl->undeadBatches);
        batch(28, 3 + b % 3, ae, pe, b, lvl->undeadBatches);
        batch(28, 3 + b % 3, pe, w - 3, b, lvl->undeadBatches);
    }
    for (int b = 0; b < lvl->taraBatches; ++b)
        batch(71, 2, 10, w - 3, b, lvl->taraBatches);
    for (int b = 0; b < lvl->bradleyCount; ++b)
        batch(70, 1, ae, pe, b, lvl->bradleyCount);
    for (int b = 0; b < lvl->subCount; ++b)
        batch(72, 1, pe, w - 3, b, lvl->subCount);
    const int bounds[] = {5, ae, pe, w - 3};
    for (int biome = 0; biome < 3; ++biome)
    {
        const int count = index == 0 ? 1 : index == 2 || biome == 1 ? 2 : 1;
        for (int i = 0; i < count; ++i)
            batch(299, 1, bounds[biome], bounds[biome + 1], i, count);
        batch(300, 1, bounds[biome], bounds[biome + 1], 0, 1);
    }
    if (index > 0) {
        spawn(33, (ae-4)*BLOCK_SIZE);
        spawn(34, (pe-7)*BLOCK_SIZE);
    }
    planning = false;
    std::stable_sort(arrivals.begin(), arrivals.end(), [](const auto &a, const auto &b) { return a.x < b.x; });
}

bool SpawnManager::campaignQuota() const
{
    for (int k : {25, 26, 27, 28, 29, 30, 31, 32})
        if (em->killCount(k) < 5)
            return false;
    for (int k : {70, 71, 72})
        if (em->killCount(k) < 3)
            return false;
    return true;
}

void SpawnManager::update(float dt, int x)
{
    if ((vehicleClock -= dt) <= 0)
    {
        const int kind = 60 + (nextVehicle++ % 4);
        int where = x + 480;
        if (!lvl->generator)
            where = std::clamp(where, 64, lvl->width * BLOCK_SIZE - 200);
        bool close = false;
        Entity *oldest = nullptr;
        int parked = 0;
        for (int i = 0; i < em->getCount(); ++i)
        {
            auto *v = dynamic_cast<Vehicle *>(em->getEntity(i));
            if (!v || !v->isActive() || v->isEnemy() || v->getOccupier())
                continue;
            if (++parked == 1 || std::abs(v->getX() - x) > std::abs(oldest->getX() - x))
                oldest = v;
            if (v->getType() == kind && std::abs(v->getX() - where) < 160)
                close = true;
        }
        if (!close)
        {
            if (parked >= 6 && oldest)
                oldest->setActive(false);
            spawn(kind, where);
        }
        vehicleClock = 18.f + roll(9);
    }
    if (phase)
    {
        updateBoss(dt, x);
        return;
    }
    if (em->reserveReturned) arrivalClock=std::max(arrivalClock,4.5f);
    arrivalClock -= dt;
    if (arrivalClock > 0 || (!lvl->generator && !wavesRemaining())) return;

    int active=0;
    for (auto* e : em->actors()) {
        if (!e->isActive()) continue;
        const int distance=std::abs(e->getX()-x);
        if (e->isEnemy()) {
            ++active;
            if (lvl->generator && distance>SCREEN_W*2 && !e->reserved) {
                e->reserved=true;
                e->reservedTime=8;
            }
        } else if (lvl->generator && !e->isPlayer() && !e->isVehicle() && distance>SCREEN_W*5)
            e->setActive(false);
    }
    // Hold the next opponent in the queue while the player is occupied.
    if (active >= (patrolArrivals < 4 ? 2 : 3)) {
        arrivalClock=1.f;
        return;
    }
    if (lvl->generator && !wavesRemaining()) planCampaignPatrol(x);
    if (!wavesRemaining()) return;
    if (lowerReward && !lvl->generator) {
        auto first=arrivals.begin()+nextArrival;
        auto low=std::find_if(first,arrivals.end(),[](const Arrival& a){return a.kind==25;});
        if (low!=arrivals.end()) std::iter_swap(first,low);
    }
    Arrival a=arrivals[nextArrival++];
    if (lvl->generator && a.kind==30 &&
        std::any_of(em->actors().begin(),em->actors().end(),[](Entity* e){return e->isActive() && e->getType()==30;})) {
        // An uncleared mummy already occupies this patrol. Put supplies nearby before the next one.
        spawn(300,x+180);
        a.kind=25;
    }
    if (auto* enemy=spawn(a.kind,lvl->reinforcementX(a.x,x),a.parachute))
        enemy->attackWait=std::max(enemy->attackWait,disruption || deathPressure ? 1.5f : 2.f);
    em->delayReserve(4.5f);
    ++patrolArrivals;
    arrivalClock = predicted==3 ? 6.f : predicted==4 ? 4.f : 4.5f;
    if (patrolArrivals%4==0) arrivalClock+=1.5f;
}

void SpawnManager::planCampaignPatrol(int x)
{
    arrivals.clear();
    nextArrival=0;
    const int types[] = {25, 26, 27, 31, 28, 30, 29, 25, 70, 71, 72};
    int index = campaignWave++ % 11, px = x + (roll(2) ? 1 : -1) * (360 + roll(380));
    if (index == 10 && lvl->getBiomeAt(px / BLOCK_SIZE) != BIOME_AQUATIC)
    {
        for (int j = 0; j < 280; ++j)
        {
            int shift = (j % 2 ? 1 : -1) * (j / 2) * BLOCK_SIZE;
            if (lvl->getBiomeAt((px + shift) / BLOCK_SIZE) == BIOME_AQUATIC)
            {
                px += shift;
                break;
            }
        }
    }
    const int count = index == 4 ? 3 + roll(3) : index == 0 || index == 7 || index == 9 ? 2 : 1;
    for (int n = 0; n < count; ++n)
    {
        int kind = lowerReward && index < 7 && roll(3) == 0 ? 25 : types[index];
        if (deathPressure && rememberedType >= 25 && rememberedType <= 31 && roll(4) == 0)
            kind = rememberedType;
        arrivals.push_back({kind,px+n*28,index==7});
    }
    if (index==3) arrivals.push_back({(campaignWave/11)%2 ? 34 : 33,px+100,false});
    if (campaignWave % 5 == 0)
        spawn(299, x + 450);
}

void SpawnManager::updateBoss(float dt, int x)
{
    if (phase == 5)
        return;
    Entity *boss = nullptr;
    int minions = 0;
    for (int i = 0; i < em->getCount(); ++i)
    {
        auto *e = em->getEntity(i);
        if (!e->isActive())
            continue;
        if (e->isBoss())
            boss = e;
        if (e->minion)
            ++minions;
    }
    if (waveAlive && !minionsPending && minions == 0)
    {
        spawn(300, x);
        waveAlive = false;
        spawnClock = 8.f;
    }
    if (boss && !boss->retreating && observedState >= 0)
    {
        if (bossTime < 20)
            bossOccupancy[observedState] += std::min(dt, 20 - bossTime);
        bossTime += dt;
        if (bossTime >= 20)
        {
            avoidedState =
                int(std::min_element(bossOccupancy.begin(), bossOccupancy.end()) - bossOccupancy.begin());
            auto *vehicle = static_cast<EnemyVehicle *>(boss);
            vehicle->tactic = avoidedState;
            vehicle->braced = avoidedState == 4 && std::fmod(bossTime - 20, 5.f) < 2.f;
        }
    }
    if (boss && boss->retreating)
    {
        retreatDistance += dt * 620;
        boss->setPos(boss->getX() + int(std::ceil(dt * 620)), boss->getY());
        if (retreatDistance > SCREEN_W || boss->getX() > x + SCREEN_W)
        {
            boss->setActive(false);
            ++phase;
            em->scoreField() += 500;
            retreatDistance = 0;
            form = 0;
            bossTime = 0;
            bossOccupancy.fill(0);
            avoidedState = -1;
        }
        return;
    }
    if (phase == 4 && !boss && bossHP[form] > 0 && em->killCount(80 + form) > 0)
        bossHP[form] = 0;
    if (phase == 4 && boss && (formClock -= dt) <= 0)
    {
        bossHP[form] = boss->getHealth();
        boss->setActive(false);
        boss = nullptr;
        for (int i = 0; i < 3; ++i)
        {
            form = (form + 1) % 3;
            if (bossHP[form] > 0)
                break;
        }
    }
    if (!boss)
    {
        if (phase < 4 && x < (phase - 1) * lvl->width * BLOCK_SIZE / 4)
            return;
        if (phase == 4 && x < 3 * lvl->width * BLOCK_SIZE / 4 - 160)
            return;
        if (phase == 4)
        {
            if (bossHP[0] + bossHP[1] + bossHP[2] == 0)
            {
                phase = 5;
                em->scoreField() += 1500;
                return;
            }
            while (!bossHP[form])
                form = (form + 1) % 3;
            if (mergeClock < 1.8f)
            {
                mergeX = std::min(x + 235, lvl->width * BLOCK_SIZE - 220);
                mergeY = lvl->groundRow(mergeX / BLOCK_SIZE) * BLOCK_SIZE - 80;
                mergeClock += dt;
                return;
            }
        }
        int k = phase < 4 ? phase - 1 : form;
        boss = spawn(80 + k, std::min(x + 340, lvl->width * BLOCK_SIZE - 220));
        if (phase == 4)
        {
            boss->fused = true;
            boss->getHealth() = bossHP[k];
            formClock = float(10 + roll(6));
        }
    }
    if (!waveAlive && (spawnClock -= dt) <= 0)
    {
        const int k = boss->getType();
        const int ground[] = {25, 26, 27, 31};
        int kind = k == 80 ? ground[roll(4)] : k == 81 ? (roll(2) ? 29 : 71) : (roll(2) ? 28 : 72);
        if (avoidedState == 3)
            kind = 26; // Shields encourage grenades or a weapon change.
        minionKind=kind;
        minionsPending=2+roll(3);
        arrivalClock=0;
        waveAlive = true;
        ++wave;
    }
    if (minionsPending && minions==0 && (arrivalClock-=dt)<=0) {
        spawn(minionKind,lvl->reinforcementX(boss->getX(),x),false,true);
        --minionsPending;
        arrivalClock=4.5f;
    }
}

int SpawnManager::patrolDirection(int playerX, int cameraX) const
{
    if (!lvl || phase) return 0;
    int nearest=std::numeric_limits<int>::max(), direction=0;
    for(auto* enemy:em->actors()) {
        if (!enemy->isEnemy() || !enemy->isActive() || enemy->reserved || enemy->retreating) continue;
        if (enemy->getX()+enemy->getW()>=cameraX && enemy->getX()<cameraX+SCREEN_W) return 0;
        const int dx=enemy->getX()+enemy->getW()/2-playerX;
        if (std::abs(dx)<nearest) { nearest=std::abs(dx); direction=dx<0 ? -1 : 1; }
    }
    return direction;
}

std::string SpawnManager::objective(int direction) const
{
    if (phase)
        return phase == 5   ? "BOSSES DEFEATED"
               : phase == 4 ? "ULTIMATE BOSS"
                            : "BOSS PHASE " + std::to_string(phase) + "/4";
    if (lvl->generator)
    {
        int infantry = 0, vehicles = 0;
        for (int k : {25, 26, 27, 28, 29, 30, 31, 32})
            infantry += std::min(5, em->killCount(k));
        for (int k : {70, 71, 72})
            vehicles += std::min(3, em->killCount(k));
        return "ENEMIES " + std::to_string(infantry) + "/40   VEHICLES " + std::to_string(vehicles) + "/9";
    }
    int remaining = int(arrivals.size() - nextArrival);
    for (int i = 0; i < em->getCount(); ++i)
        remaining += em->getEntity(i)->isActive() && em->getEntity(i)->isEnemy();
    const char* instruction = !remaining ? "REACH THE EXIT" : direction<0 ? "PATROL WEST" :
        direction>0 ? "PATROL EAST" : "CLEAR THE AREA";
    return "ENEMIES " + std::to_string(remaining) + "   " + instruction;
}

void SpawnManager::renderMerge(int cx, int cy) const
{
    if (!Renderer::window || phase != 4 || mergeClock <= 0 || mergeClock >= 1.8f)
        return;
    float fraction = std::min(1.f, mergeClock / 1.25f);
    float travel = 1 - fraction;
    const char *art[] = {"Sprites/4x upscaled/ironMoving.png", "Sprites/4x upscaled/flyingTara.png",
                         "Sprites/4x upscaled/subMaring.png"};
    const sf::IntRect frames[] = {{4, 0, 176, 114}, {0, 0, 319, 145}, {0, 0, 371, 184}};
    for (int i = 0; i < 3; ++i)
    {
        sf::Sprite sprite(gameTexture(art[i]), frames[i]);
        sprite.setOrigin(frames[i].width / 2.f, frames[i].height / 2.f);
        float scale = 128.f / frames[i].width;
        sprite.setScale(scale, scale);
        sprite.setPosition(mergeX - cx + (i - 1) * 280 * travel, mergeY - cy - (i == 1 ? 200 : 20) * travel);
        Renderer::window->draw(sprite);
    }
    if (fraction >= 1)
    {
        float fade = std::clamp((mergeClock - 1.25f) / .55f, 0.f, 1.f);
        float radius = 12 + fade * 108;
        sf::CircleShape flash(radius, 32);
        flash.setOrigin(radius, radius);
        flash.setPosition(float(mergeX - cx), float(mergeY - cy));
        flash.setFillColor({255, 171, 63, sf::Uint8((1 - fade) * 215)});
        Renderer::window->draw(flash);
    }
}
