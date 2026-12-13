#include "Game.h"
#include "Enemy.h"
#include "InteractableObject.h"
#include "Collectible.h"
#include "Weapon.h"
#include "Wingman.h"
#include <chrono>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>

class MissionArchive::Stream
{
  public:
    std::string buffer;
    size_t pos = 0;
    bool reading = false;
    template <class T> void field(T &value)
    {
        static_assert(std::is_trivially_copyable_v<T>);
        if (!reading)
            buffer.append(reinterpret_cast<const char *>(&value), sizeof(T));
        else
        {
            if (pos > buffer.size() || buffer.size() - pos < sizeof(T))
                throw std::runtime_error("Incomplete timeline frame");
            std::memcpy(&value, buffer.data() + pos, sizeof(T));
            pos += sizeof(T);
        }
    }
    template <class... T> void operator()(T &...value)
    {
        (field(value), ...);
    }
    template <class T> void list(std::vector<T> &values)
    {
        size_t count = values.size();
        field(count);
        if (reading)
        {
            if (count > 100000)
                throw std::runtime_error("Invalid timeline list");
            values.resize(count);
        }
        for (auto &value : values)
            field(value);
    }
    template <class R> void engine(R &engine)
    {
        std::vector<char> data;
        if (!reading)
        {
            std::ostringstream text;
            text << engine;
            const auto str = text.str();
            data.assign(str.begin(), str.end());
        }
        list(data);
        if (reading)
        {
            std::istringstream text(std::string(data.begin(), data.end()));
            text >> engine;
        }
    }
};

namespace
{
PlayerSoldier *makeSoldier(int slot)
{
    switch (slot)
    {
    case 0:
        return new Marco();
    case 1:
        return new Tarma();
    case 2:
        return new Eri();
    default:
        return new Fiolina();
    }
}
Firearm *makeGun(int type, int count)
{
    switch (type)
    {
    case 600:
        return new HeavyMachineGun(count);
    case 601:
        return new RocketLauncher(count);
    case 602:
        return new FlameShot(count);
    case 603:
        return new LaserGun(count);
    default:
        return nullptr;
    }
}
} // namespace

void MissionArchive::transfer(PlayState &world, Stream &ar)
{
    auto &lm = *world.levelManager;
    int stage = world.currentLevel;
    ar(stage);
    if (ar.reading && stage != world.currentLevel)
    {
        lm.loadLvl(stage);
        world.currentLevel = stage;
        world.spawner.init(world.entityManager, lm.getCurrentLvl());
    }
    auto &level = *lm.getCurrentLvl();
    auto &em = *world.entityManager;
    auto &spawn = world.spawner;
    ar(world.clearedStage, world.finishedCard, world.transitionTime);
    ar(world.checkpointAge, world.lastInput, world.searchDirection);
    ar(world.fusionMask, world.fusionUsed, world.fusionCooldown, world.autoTime, world.decisionTime,
       world.autoInput);
    ar(world.tookDamage, world.developer, world.levelLoaded, world.ended, em.score, em.nextId, em.kills);
    ar(lm.sceneTime, lm.cameraX, lm.cameraY, lm.raining, lm.rainTimer, lm.rainDur);
    ar.list(lm.craters);
    ar.engine(lm.weather);
    ar.engine(em.random);
    ar.engine(*spawn.trialRandom);
    const auto restoredRng = *spawn.trialRandom;
    ar(spawn.phase, spawn.form, spawn.wave, spawn.campaignWave, spawn.spawnClock, spawn.formClock,
       spawn.retreatDistance, spawn.mergeClock, spawn.mergeX, spawn.mergeY, spawn.waveAlive, spawn.bossHP);
    if (level.generator)
    {
        std::size_t count = level.edits.size();
        ar(count);
        if (ar.reading)
        {
            level.edits.clear();
            for (size_t i = 0; i < count; ++i)
            {
                int x, y;
                char tile;
                ar(x, y, tile);
                level.edits[{x, y}] = tile;
            }
        }
        else
            for (auto &[pos, tile] : level.edits)
            {
                int x = pos.first, y = pos.second;
                ar(x, y, tile);
            }
    }
    else
        for (int y = 0; y < level.height; ++y)
        {
            if (ar.reading)
            {
                if (ar.pos + level.width > ar.buffer.size())
                    throw std::runtime_error("Incomplete terrain");
                std::memcpy(level.map[y], ar.buffer.data() + ar.pos, level.width);
                ar.pos += level.width;
            }
            else
                ar.buffer.append(level.map[y], level.width);
        }
    ar(em.counterattack,em.reserveArrival,em.battle);
    ar.list(spawn.arrivals);
    ar(spawn.patrolArrivals, spawn.minionsPending, spawn.minionKind);
    ar(spawn.nextArrival, spawn.arrivalClock, spawn.vehicleClock, spawn.nextVehicle, spawn.bossTime);
    ar(spawn.bossOccupancy, spawn.predicted, spawn.observedState, spawn.avoidedState, spawn.rememberedType,
       spawn.lowerReward, spawn.deathPressure, spawn.disruption);
    ar.list(em.shots);
    ar.list(em.flashes);
    auto soldierState = [&](PlayerSoldier &s)
    {
        ar(s.reserveAmmo, s.lives, s.grenades, s.fireBombs, s.fireBombSelected, s.saturation, s.invincible, s.immunity,
           s.power, s.form, s.transformTime, s.aim, s.cooldown, s.knifeCooldown, s.grenadeCooldown, s.knifeTime,
           s.runTime, s.runFrame, s.fireTime, s.heavyGun, s.enterRequested, s.triggerHeld, s.jumpWasDown,
           s.enterWasDown, s.flameCharged, s.knifeWasDown, s.wantsSupplies, s.keepWeapon, s.currentWeapon);
        int count = s.weaponCount;
        ar(count);
        if (ar.reading && (count < 0 || count > int(s.weapons.size())))
            throw std::runtime_error("Invalid inventory");
        for (int i = 0; i < count; ++i)
        {
            int kind = 0, ammo = 0;
            if (!ar.reading)
            {
                kind = s.weapons[i]->getType();
                ammo = s.weapons[i]->getAmmo();
            }
            ar(kind, ammo);
            if (ar.reading)
            {
                if (!s.weapons[i] || s.weapons[i]->getType() != kind)
                {
                    delete s.weapons[i];
                    s.weapons[i] = makeGun(kind, ammo);
                }
                else
                    s.weapons[i]->ammoField() = ammo;
            }
        }
        if (ar.reading)
        {
            for (int i = count; i < s.weaponCount; ++i)
            {
                delete s.weapons[i];
                s.weapons[i] = nullptr;
            }
            s.weaponCount = count;
            s.updateAnimation(0);
        }
    };
    auto entityState = [&](Entity &e)
    {
        ar(e.x, e.y, e.width, e.height, e.velocityX, e.velocityY, e.active, e.facingRight, e.remainderX,
           e.remainderY, e.onGround, e.dormant, e.parachute, e.landedPara, e.phaseTwo, e.grudge, e.wounded,
           e.contactWait, e.fractionalDamage, e.attackWait, e.minion, e.retreating, e.fused, e.seen, e.reserved,
           e.contactHeld, e.reservedTime, e.pursuitTime, e.pursuitOffset, e.pace);
        ar(e.neuralControl,e.intent,e.decisionWait);
        ar.list(e.outgoing);
        if (auto *d = dynamic_cast<DamagableEntity *>(&e))
            ar(d->health, d->maxHealth, d->stateTimer, d->damageState);
        if (auto *s = dynamic_cast<PlayerSoldier *>(&e))
            soldierState(*s);
        if (auto *v = dynamic_cast<Vehicle *>(&e))
            ar(v->independentAim, v->bearing, v->gunTimer, v->ordnanceTimer, v->missiles, v->missileMode, v->frameTime, v->frameIndex, v->enterWasDown);
        if (auto *v = dynamic_cast<EnemyVehicle *>(&e))
            ar(v->targetX, v->hasTarget, v->tactic, v->braced);
        if (auto *n = dynamic_cast<Enemy *>(&e))
        {
            ar(n->firePose, n->targetX, n->animationTime, n->frameIndex);
            if (ar.reading)
                n->animateWalk(0);
        }
        if (auto* robot = dynamic_cast<FactoryRobot*>(&e))
            ar(robot->animation, robot->firing, robot->hurt, robot->targetX, robot->targetY, robot->lastHP);
        if (auto *ally = dynamic_cast<Wingman *>(&e))
            ar(ally->team, ally->remaining, ally->hp, ally->grenades, ally->shotWait, ally->think,
               ally->intent);
        if (auto *p = dynamic_cast<Pow *>(&e))
            ar(p->freed, p->animationTime, p->frameIndex);
        if (auto *box = dynamic_cast<Supply *>(&e))
        {
            int gun = box->firearm ? box->firearm->getType() : 0,
                ammo = box->firearm ? box->firearm->getAmmo() : 0;
            ar(gun, ammo);
            if (ar.reading)
            {
                delete box->firearm;
                box->firearm = makeGun(gun, ammo);
            }
        }
        if (ar.reading)
            e.setCollisionLevel(&level);
    };
    int count = em.getCount();
    ar(count);
    std::vector<Entity *> old;
    if (ar.reading)
        old.swap(em.entities);
    Vehicle *mounted = nullptr;
    for (int i = 0; i < count; ++i)
    {
        Entity *e = ar.reading ? nullptr : em.entities[i];
        int id = e ? e->entityId : 0, kind = e ? e->getType() : 0;
        ar(id, kind);
        if (ar.reading)
        {
            auto it = std::find_if(old.begin(), old.end(), [&](Entity *item)
                                   { return item && item->entityId == id && item->getType() == kind; });
            if (it != old.end())
            {
                e = *it;
                *it = nullptr;
            }
            else if (kind < 4)
                e = makeSoldier(kind);
            else if (kind == 40 || kind == 41)
                e = new Turkey(0, 0, kind == 41);
            else
                e = spawn.makeEntity(kind, 0);
            if (!e)
                throw std::runtime_error("Unknown timeline actor");
            e->entityId = id;
            em.entities.push_back(e);
            if (auto *soldier = dynamic_cast<PlayerSoldier *>(e))
                world.playableCharacter = soldier;
        }
        entityState(*e);
        if (auto *v = dynamic_cast<Vehicle *>(e))
        {
            bool occupied = v->occupier != nullptr;
            ar(occupied);
            if (ar.reading)
            {
                v->occupier = nullptr;
                if (occupied)
                    mounted = v;
            }
        }
    }
    for (auto *e : old)
        delete e;
    if (ar.reading && mounted)
        mounted->occupier = world.playableCharacter;
    for (int slot = 0; slot < 4; ++slot)
    {
        auto &reserve = world.reserves[slot];
        bool present = bool(reserve);
        ar(present);
        if (ar.reading)
        {
            if (!present)
                reserve.reset();
            else if (!reserve)
                reserve.reset(makeSoldier(slot));
        }
        if (present)
            entityState(*reserve);
    }
    // Older branch snapshots end after the roster. Their shields start a fresh guard cycle.
    const bool legacyGuards = ar.reading && ar.pos == ar.buffer.size();
    for (auto* actor : em.entities) {
        if (auto* guard = dynamic_cast<shieldedSoldier*>(actor)) {
            if (legacyGuards) {
                guard->guardTime = 0;
                guard->exposedFacingRight = false;
            } else {
                ar(guard->guardTime, guard->exposedFacingRight);
            }
        }
    }
    // Keep the two-field shield records above readable from existing branch files.
    const bool hasDurations = !ar.reading || ar.pos < ar.buffer.size();
    for (auto* actor : em.entities) {
        if (auto* guard = dynamic_cast<shieldedSoldier*>(actor)) {
            if (hasDurations) ar(guard->guardDuration, guard->reloadDuration);
            else {
                guard->guardDuration = legacyGuards ? 0.f : 3.2f;
                guard->reloadDuration = 1.4f;
            }
            if (ar.reading) guard->showShieldPose();
        }
    }
    if (ar.reading)
    {
        *spawn.trialRandom = restoredRng;
        world.score = em.score;
        world.scoreTxt.setString("SCORE " + std::to_string(em.score));
        world.bindStats();
        world.lastBiome = -1;
        world.biomeFade = 0;
        world.refreshBackdrop();
    }
}

std::string MissionArchive::save(PlayState &world)
{
    Stream s;
    transfer(world, s);
    return std::move(s.buffer);
}
void MissionArchive::restore(PlayState &world, const std::string &frame)
{
    Stream s;
    s.buffer = frame;
    s.reading = true;
    transfer(world, s);
}

void MissionTimeline::capture(PlayState &world)
{
    if (branches.empty())
        branches.push_back({0, 0, {}});
    history.push_back(MissionArchive::save(world));
    if (history.size() > 601)
        history.pop_front();
}
void MissionTimeline::store(unsigned id)
{
    if (directory.empty())
    {
        directory = PlayerStyle::dataDirectory() / "timelines" /
                    std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    }
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error)
        return;
    std::ofstream file(directory / (std::to_string(id) + ".branch"), std::ios::binary);
    auto &branch = branches[id];
    file << "MS-TIMELINE-2 " << branch.parent << " " << branch.fork << "\n";
    file.write(branch.tip.data(), branch.tip.size());
}
void MissionTimeline::rewind()
{
    if (reversing() || history.size() < 2)
        return;
    activeFork = nextFork++;
    branches[current].tip = history.back();
    store(current);
    framesLeft = int(history.size()) - 1;
}
void MissionTimeline::stepBack(PlayState &world)
{
    if (!framesLeft)
        return;
    history.pop_back();
    MissionArchive::restore(world, history.back());
    if (--framesLeft == 0)
    {
        const unsigned parent = current;
        current = unsigned(branches.size());
        branches.push_back({parent, activeFork, history.back()});
        forks.push_back({parent, current});
        selectedFork = unsigned(forks.size() - 1);
        store(current);
        std::ofstream node(directory / ("fork-" + std::to_string(activeFork) + ".node"), std::ios::binary);
        node << "MS-FORK-2 " << parent << " " << current << "\n";
        node.write(history.back().data(), history.back().size());
    }
}
void MissionTimeline::switchBranch(PlayState &world, bool previousFork)
{
    if (forks.empty() || reversing())
        return;
    if (previousFork)
        selectedFork = (selectedFork + unsigned(forks.size()) - 1) % unsigned(forks.size());
    const auto fork = forks[selectedFork];
    const unsigned next = current == fork.parent ? fork.child : fork.parent;
    if (branches[next].tip.empty())
        return;
    branches[current].tip = MissionArchive::save(world);
    store(current);
    current = next;
    MissionArchive::restore(world, branches[next].tip);
    history.clear();
    history.push_back(branches[next].tip);
}
