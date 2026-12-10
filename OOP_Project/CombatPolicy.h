#pragma once
#include "Neat.h"
#include <filesystem>
class Entity;
class Level;
struct Attack;

namespace combat
{
neat::Genome founder(bool enemy, const std::filesystem::path &profile = "evolution-profile.csv");
neat::Inputs enemyView(Entity &enemy, Entity &player, const Level &level, const std::vector<Attack> &shots);
} // namespace combat
