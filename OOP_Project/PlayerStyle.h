#pragma once
#include <array>
#include <deque>
#include <filesystem>
#include <map>
#include <random>
#include <string>
#include <vector>

struct StyleInput
{
    float movement = 0, health = 1, enemyDistance = 1000, aim = 0;
    int weapon = 0, enemyType = -1, biome = 1, nearby = 0, stage = 0, grenadeStock = 0, ammo = -1,
        lifeCount = 8, score = 0;
    float screenX = .5f, altitude = .5f, checkpointAge = 0;
    bool supply = false, prisoner = false, boss = false, ground = true, damage = false;
    bool jump = false, shoot = false, knife = false, grenade = false, swap = false, mounted = false,
         threat = false, cover = false;
};

class PlayerStyle
{
    using Row = std::array<std::string, 10>;
    std::vector<Row> rows;
    std::map<std::string, std::pair<double, long>> samples;
    std::minstd_rand random{3157};
    float previousMove = 0;
    long ticks = 0, burstTicks = 0, idleTicks = 0, airTicks = 0, mountTicks = 0, gapTicks = 0;
    StyleInput previous;
    std::array<long, 5> weaponUse{};
    int sessions = 0;
    double playedMinutes = 0;
    void record(const char *key, double observation);
    double value(const char *key, double fallback) const;

  public:
    bool load(const std::filesystem::path &path);
    bool save(const std::filesystem::path &path) const;
    void observe(const StyleInput &input);
    void beginSession()
    {
        ++sessions;
    }
    StyleInput imitate(float enemyX, bool threat);
    static std::filesystem::path dataDirectory();
};

class EncounterMemory
{
    std::array<std::array<float, 5>, 5> transitions{};
    std::array<float, 5> occupancy{};
    struct Death
    {
        float x, health, age;
        int weapon, enemy, biome, nearby;
    };
    std::deque<Death> deaths;
    std::deque<StyleInput> recent;
    float clock = 0, disruptionClock = 0;
    int lastState = 4, previousState = 4;
    float expectedFinish = 0, averageMidpoint = 0;
    std::array<std::array<float, 5>, 5> sequenceGain{};
    float oldScore = 0;
    int midpoint = -1;

  public:
    void load();
    void save() const;
    void observe(const StyleInput &input, float dt, int score, bool halfway);
    void death(const StyleInput &input, float x);
    void finish(int score);
    int predicted() const;
    int currentState() const
    {
        return lastState;
    }
    bool disrupt() const;
    bool lowerReward(int score) const;
    int rememberedThreat(const StyleInput &input, float x) const;
};

std::filesystem::path chooseFingerprint(bool exporting);
