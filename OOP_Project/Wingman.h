#pragma once
#include "Soldier.h"
#include "PlayerStyle.h"
#include <memory>
class Wingman : public Entity
{
    friend class MissionArchive;
    std::unique_ptr<PlayerSoldier> avatar;
    int team = 15;
    float remaining = 30, shotWait = 0, think = 0;
    float hp = 400;
    int grenades = 10;
    StyleInput intent;

  public:
    explicit Wingman(bool ghost);
    void selectTeam(int mask);
    void command(Entity &player, Entity *enemy, PlayerStyle *profile, float dt);
    void update(float dt) override;
    void render(int camX, int camY) override;
    void hit(float damage);
};
