#include "CombatPolicy.h"
#include "Entity.h"
#include "LevelManager.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>

namespace combat
{
neat::Genome founder(bool enemy, const std::filesystem::path &path)
{
    using namespace neat;
    // Columns D and E are a behavioral prior and its confidence. Each mapped
    // observable drives a hidden unit through D, then its actuator through E.
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open NEAT founder profile: " + path.string());
    std::map<std::string, std::pair<float, float>> parameters;
    std::string line;
    std::getline(input, line);
    while (std::getline(input, line))
    {
        std::istringstream row(line);
        std::string id, category, key, value, weight;
        for (auto *field : {&id, &category, &key, &value, &weight})
            std::getline(row, *field, ',');
        if (category != "METADATA")
            parameters.emplace(key, std::make_pair(std::stof(value), std::stof(weight)));
    }
    Genome g;
    const int output = SensorCount + 1;
    g.nodes.resize(output);
    std::iota(g.nodes.begin(), g.nodes.end(), 0);
    int hidden = output + ActionCount;
    auto prior = [&](Sensor sensor, Action action, const char *key, float polarity = 1.f)
    {
        auto [value, confidence] = parameters.at(key);
        const int node = hidden++;
        g.nodes.push_back(node);
        g.genes.push_back({int(g.genes.size()), sensor, node, value, true});
        g.genes.push_back({int(g.genes.size()), node, output + action, polarity * confidence, true});
    };
    prior(ObjectiveX, Move, "aggressive_pursuit_ratio");
    prior(TargetSide, Turn, "nearest_enemy_targeting");
    prior(TargetBearing, Aim, "shot_tracking_accuracy");
    prior(TargetBearing, Aim, "slug_cannon_aim_precision");
    prior(OpponentVY, Aim, "lead_shot_tendency", -1);
    prior(OpponentVX, Move, "enemy_pattern_adaptation_rate");
    prior(EnemyPresent, Shoot, "trigger_hold_ratio");
    prior(BlastTarget, Throw, "explosive_preference");
    prior(CloseTarget, Melee, "short_range_weapon_bias");
    prior(Obstructed, Jump, "platform_jump_precision");
    prior(ShotPresent, Jump, "jump_evade_frequency");
    if (!enemy)
    {
        prior(VehicleNearby, UseVehicle, "vehicle_board_eagerness");
        prior(Mounted, UseVehicle, "vehicle_board_eagerness", -1);
        prior(SupplyNearby, Collect, "ammo_pickup_priority");
        prior(AirborneTarget, Descend, "vertical_layer_preference");
    }
    for (int action = 0; action < ActionCount; ++action)
        g.nodes.push_back(output + action);
    return g;
}

neat::Inputs enemyView(Entity &e, Entity &hero, const Level &level, const std::vector<Attack> &shots)
{
    using namespace neat;
    Inputs in{};
    float x = e.getX() + e.getW() * .5f, y = e.getY() + e.getH() * .4f;
    float dx = hero.getX() + hero.getW() * .5f - x, dy = hero.getY() + hero.getH() * .5f - y;
    in[Grounded] = e.isOnGround();
    in[Facing] = e.isFacingRight() ? 1.f : -1.f;
    auto *health = dynamic_cast<DamagableEntity *>(&e);
    if (health)
        in[Health] = float(e.getHealth()) / std::max(1, health->getMaxHealth());
    in[VerticalSpeed] = e.getSpeedY() / MAX_FALL;
    if (std::abs(dx) < SCREEN_W && std::abs(dy) < SCREEN_H)
    {
        float side = dx >= 0 ? 1.f : -1.f;
        in[EnemyPresent] = 1;
        in[TargetSide] = side;
        in[EnemyX] = dx / SCREEN_W;
        in[EnemyY] = dy / SCREEN_H;
        in[TargetBearing] = std::atanh(
            std::clamp(std::atan2(-dy, std::max(1.f, std::abs(dx) - e.getW() * .5f)) * float(180 / PI) / 100.f,
                       -.95f, .95f));
        in[OpponentVX] = std::clamp(hero.getSpeedX() / 400.f, -1.f, 1.f);
        in[OpponentVY] = std::clamp(hero.getSpeedY() / 600.f, -1.f, 1.f);
        in[ObjectiveX] =
            side * std::clamp((std::abs(dx) - (e.getType() == 28 || e.getType() == 30 ? 0.f : 200.f)) / 120.f,
                              -1.f, 1.f);
        in[CloseTarget] = std::abs(dx) < 65 && std::abs(dy) < 80;
        in[AirborneTarget] = std::clamp(dy / 160.f, -1.f, 1.f);
        const int col = int(std::floor((x + side * (e.getW() * .5f + 8)) / BLOCK_SIZE));
        in[Obstructed] = level.getBlock(col, (e.getY() + e.getH() - 12) / BLOCK_SIZE) == BLOCK_SOLID;
    }
    float nearest = 320.f * 320;
    for (const auto &shot : shots)
    {
        if (shot.hostile || shot.kind == AttackKind::Burst || shot.kind == AttackKind::BeamTrail ||
            shot.kind == AttackKind::FlameTrail)
            continue;
        float sx = shot.x - x, sy = shot.y - y, d = sx * sx + sy * sy;
        if (d < nearest)
        {
            nearest = d;
            in[ShotPresent] = 1;
            in[ShotX] = sx / 320;
            in[ShotY] = sy / 320;
        }
    }
    return in;
}
} // namespace combat
