#include "Wingman.h"
#include "Renderer.h"
#include <algorithm>
#include <bit>
#include <cmath>
Wingman::Wingman(bool ghost) : avatar(std::make_unique<Marco>())
{
    type = ghost ? 91 : 90;
    setSize(32, 86);
    if (ghost)
        remaining = -1;
}
void Wingman::selectTeam(int mask)
{
    if (std::popcount(unsigned(mask & 15)) < 2)
        return;
    team = mask & 15;
    int g = 0, n = 0;
    for (int i = 0; i < 4; ++i)
        if (team & (1 << i))
        {
            g += i == 2 ? 20 : i == 1 ? 10 : 8;
            ++n;
        }
    grenades = g / n;
}
void Wingman::command(Entity &player, Entity *enemy, PlayerStyle *style, float dt)
{
    const bool ghost = type == 91;
    const int distance = player.getX() - x;
    think -= dt;
    shotWait -= dt;
    if (think <= 0)
    {
        think = .12f;
        if (ghost && style)
            intent = style->imitate(enemy ? float(enemy->getX() - x) : float(distance),
                                    enemy && std::abs(enemy->getX() - x) < 160);
        else
        {
            intent = {};
            intent.shoot = enemy != nullptr;
            intent.grenade = enemy && std::abs(enemy->getX() - x) > 180 && grenades > 0;
            intent.jump = std::abs(distance) > 200;
        }
    }
    float speed = 180.f;
    if (!ghost && (team & 2))
        speed *= 1.f - .2f / std::popcount(unsigned(team));
    velocityX = std::abs(distance) > 100 ? (distance > 0 ? speed : -speed)
                : ghost                  ? intent.movement * speed
                                         : 0.f;
    if (isOnGround() && (intent.jump || std::abs(player.getY() - y) > 50))
        velocityY = JUMP_FORCE;
    if (!enemy || std::abs(enemy->getX() - x) > 650)
        return;
    facingRight = enemy->getX() > x;
    float dx = float(std::max(1, std::abs(enemy->getX() - x)));
    float angle = float(std::atan2(y + height * .4f - enemy->getY() - enemy->getH() * .4f, dx) * 180 / PI);
    if (shotWait > 0)
        return;
    if (!intent.shoot && !intent.grenade && !intent.knife)
        return;
    if (intent.grenade && grenades > 0)
    {
        --grenades;
        bool fire = !ghost && (team & 4);
        emit(fire ? AttackKind::FireBomb : AttackKind::Grenade, 45, std::sqrt(dx * GRAVITY), ghost ? 1.f : 5.f,
             fire ? 72.f : 48.f);
        if (!ghost && (team & 4) && remaining > 20)
            emit(AttackKind::FireBomb, 45, std::sqrt((dx + 2 * BLOCK_SIZE) * GRAVITY), 5, 72);
        shotWait = 1.4f;
    }
    else if (intent.knife && dx < 45 && (ghost || !(team & 4)))
    {
        emit(AttackKind::Knife, 0, 0, ghost ? .4f : (team & 8) ? 1.5f : 2.f, 0, .02f);
        outgoing.back().piercing = (team & 1) != 0;
        shotWait = .5f;
    }
    else if (intent.shoot)
    {
        const AttackKind ghostGun[] = {AttackKind::Bullet, AttackKind::Bullet, AttackKind::Rocket,
                                       AttackKind::Flame, AttackKind::Beam};
        auto kind = ghost ? ghostGun[intent.weapon] : AttackKind::Bullet;
        // A ghost laser deals a scaled hit instead of inheriting the player's instant kill.
        if (ghost && kind == AttackKind::Beam)
            kind = AttackKind::Bullet;
        emit(kind, angle, kind == AttackKind::Rocket ? 500.f : 1100.f,
             ghost ? (intent.weapon == 2 ? 1.f : .6f) : 3.f, kind == AttackKind::Rocket ? 48.f : 0.f);
        float rate = 4;
        if (!ghost)
        {
            int n = std::popcount(unsigned(team));
            rate *= 1.f + ((team & 1 ? .25f : 0) + (team & 4 ? -.2f : 0) + (team & 8 ? .1f : 0)) / n;
        }
        if (!ghost && remaining > 20)
        {
            if (team & 1)
            {
                facingRight = !facingRight;
                emit(AttackKind::Bullet, angle, 1100, 3);
                facingRight = !facingRight;
            }
            if (team & 8)
                rate *= 2;
        }
        shotWait = 1.f / rate;
    }
}
void Wingman::update(float dt)
{
    if (type == 90 && (remaining -= dt) <= 0)
    {
        active = false;
        return;
    }
    applyGravity(dt);
    velocityY = std::min(velocityY, MAX_FALL);
    moveWithTerrain(dt, true);
    avatar->setCollisionLevel(getCollisionLevel());
    avatar->presentAt(*this, dt, type == 91 ? sf::Color(157, 216, 255, 120) : sf::Color(255, 217, 138));
}
void Wingman::render(int cx, int cy)
{
    avatar->render(cx, cy);
}
void Wingman::hit(float damage)
{
    if (type == 91 && (hp -= damage) <= 0)
        active = false;
}
