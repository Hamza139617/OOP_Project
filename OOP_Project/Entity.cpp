#include"Entity.h"
#include <cstdlib>
#include<iostream>
#include "Collectible.h"
#include "Vehicle.h"
#include "Soldier.h"
#include "LevelManager.h"
#include <algorithm>
#include <cmath>

namespace {
bool blocksBody(const Level& level, int x, int y, int width, int height)
{
	if (x < 0 || y < 0 || x + width > level.width * BLOCK_SIZE ||
		y + height > level.height * BLOCK_SIZE)
		return true;

	for (int row = y / BLOCK_SIZE; row <= (y + height - 1) / BLOCK_SIZE; ++row)
	{
		for (int col = x / BLOCK_SIZE; col <= (x + width - 1) / BLOCK_SIZE; ++col)
		{
			const char tile = level.getBlock(col, row);
			if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE)
				return true;
		}
	}
	return false;
}
}

bool Entity::tryPlace(const Level& level, int newX, int newY)
{
	if (blocksBody(level, newX, newY, width, height))
		return false;
	setPos(newX, newY);
	collisionLevel = &level;
	onGround = blocksBody(level, x, y + 1, width, height);
	return true;
}

void Entity::placeOnTerrain(const Level& level, int spawnX)
{
	spawnX = std::clamp(spawnX, 0, std::max(0, level.width * BLOCK_SIZE - width));
	int spawnY = 0;
	while (!blocksBody(level, spawnX, spawnY + 1, width, height))
		++spawnY;
	setPos(spawnX, spawnY);
	collisionLevel = &level;
	setVel(0, 0);
	onGround = !blocksBody(level, x, y, width, height);
}

void Entity::moveWithTerrain(float dt, bool allowStep)
{
	remainderX += velocityX * dt;
	remainderY += velocityY * dt;
	const int dx = static_cast<int>(remainderX);
	const int dy = static_cast<int>(remainderY);
	remainderX -= dx;
	remainderY -= dy;

	if (!collisionLevel)
	{
		x += dx;
		y += dy;
		onGround = false;
		return;
	}

	const Level& level = *collisionLevel;
	const int stepX = dx < 0 ? -1 : 1;
	const int stepY = dy < 0 ? -1 : 1;
	for (int i = 0; i < std::abs(dx); ++i)
	{
		if (blocksBody(level, x + stepX, y, width, height))
		{
			int rise = 0;
			if (allowStep && velocityY >= 0 && blocksBody(level, x, y + 1, width, height))
			{
				for (int candidate = 1; candidate <= MAX_STEP; ++candidate)
				{
					if (blocksBody(level, x, y - candidate, width, height))
						break;
					if (!blocksBody(level, x + stepX, y - candidate, width, height))
					{
						rise = candidate;
						break;
					}
				}
			}
			if (rise == 0)
			{
				velocityX = remainderX = 0;
				break;
			}
			y -= rise;
		}
		x += stepX;
	}

	for (int i = 0; i < std::abs(dy); ++i)
	{
		if (blocksBody(level, x, y + stepY, width, height))
		{
			velocityY = remainderY = 0;
			break;
		}
		y += stepY;
	}

	// Half-open bounds allow exact contact while preserving support at either edge.
	onGround = velocityY >= 0 && blocksBody(level, x, y + 1, width, height);
	if (onGround)
		velocityY = remainderY = 0;
}

bool Entity::advanceShot(float& shotX, float shotY, float speed, float dt, float range) const
{
	const float nextX = shotX + speed * dt;
	if (std::abs(nextX - x) >= range)
		return false;
	if (collisionLevel)
	{
		const int first = static_cast<int>(std::floor(std::min(shotX, nextX)));
		const int last = static_cast<int>(std::floor(std::max(shotX, nextX)));
		const int rowY = static_cast<int>(std::floor(shotY));
		if (blocksBody(*collisionLevel, first, rowY, last - first + 1, 1))
			return false;
	}
	shotX = nextX;
	return true;
}

DamagableEntity::DamagableEntity() :health(BASE_HP), maxHealth(BASE_HP), damageState(HEALTHY), stateTimer(0.0f) {}
bool DamagableEntity::takeDamage(int dmg)
{
	if (damageState == DEAD) // dead
	{
		return false;
	}
	if (stateTimer > 0.0f)
	{
		damageState++;
		if (damageState >= DEAD)
		{
			damageState = DEAD;
			active = false;
			return true;
		}
		stateTimer = DAMAGE_WINDOW;
	}
	else
	{
		health -= dmg;
		if (health <= 0)
		{
			health = 0;
			damageState = DEAD;
			active = false;
			return true;
		}
		stateTimer = DAMAGE_WINDOW;
		damageState = INJURED;

	}
	if (damageState == DEAD)
	{
		active = false;
		return true;
	}
	return false;
}
void DamagableEntity::updateDamageState(float t)
{
	if (stateTimer > 0.0f)
	{
		stateTimer -= t;
		if (stateTimer <= 0.0f)
		{
			stateTimer = 0.0f;
			if (damageState != DEAD)
				damageState = HEALTHY;
		}
	}
}
bool DamagableEntity::isDead()const { return damageState == DEAD; }
int DamagableEntity::getHealth()const { return health; }
int DamagableEntity::getMaxHealth()const { return maxHealth; }
int DamagableEntity::getDamageState()const { return damageState; }
void DamagableEntity::setHealth(int hp) { health = hp; maxHealth = hp; }
void DamagableEntity::heal(int hp)
{
	health += hp;
	if (health > maxHealth)health = maxHealth;
}

void EntityManager::remove(Entity* entity)
{
	const auto found = std::find(entities.begin(), entities.end(), entity);
	if (found == entities.end()) return;
	delete *found;
	entities.erase(found);
}

void EntityManager::cleanup(const Entity* retained)
{
	const auto end = std::remove_if(entities.begin(), entities.end(), [retained](Entity* entity) {
		if (entity == retained || entity->isActive()) return false;
		delete entity;
		return true;
	});
	entities.erase(end, entities.end());
}

namespace {
bool shotHits(Entity& shooter, const EntityRect& target)
{
	if (!shooter.getShowBullet()) return false;
	const int shotX = shooter.getBulletX();
	const int shotY = shooter.getBulletY();
	const int halfHeight = std::max(1, shooter.getBulletHeight() / 2);
	const EntityRect shot {shotX, shotY - halfHeight, 1, 2 * halfHeight};
	if (!shot.overlaps(target)) return false;
	shooter.getShowBullet() = false;
	shooter.getIsFire() = false;
	return true;
}

}

void EntityManager::update(float dt, const Level* level)
{
	PlayerSoldier* player = nullptr;
	Vehicle* occupied = nullptr;
	for (Entity* entity : entities)
	{
		if (auto* soldier = dynamic_cast<PlayerSoldier*>(entity))
			player = soldier;
		if (auto* vehicle = dynamic_cast<Vehicle*>(entity); vehicle && vehicle->getOccupier())
			occupied = vehicle;
	}

	if (player && player->isActive() && player->getInVehicle())
	{
		for (Entity* entity : entities)
		{
			if (!entity->isActive() || (entity->getType() != 60 && entity->getType() != 61))
				continue;
			auto* vehicle = static_cast<Vehicle*>(entity);
			if (vehicle->getBounds().overlaps(player->getBounds()) && vehicle->tryEnter(*player))
			{
				occupied = vehicle;
				break;
			}
		}
	}

	Entity* target = occupied ? static_cast<Entity*>(occupied) : static_cast<Entity*>(player);
	for (Entity* entity : entities)
	{
		if (!entity->isActive()) continue;
		if (target && target->isActive() && entity->isEnemy())
			entity->moveTowardPlayer(target->getX());
		entity->setCollisionLevel(level);
		entity->update(dt);
	}
	if (!target || !target->isActive()) return;

	const EntityRect targetBox = target->getBounds();
	std::vector<Entity*> drops;
	for (Entity* entity : entities)
	{
		if (!entity->isActive()) continue;
		const EntityRect bounds = entity->getBounds();
		const int type = entity->getType();
		if (entity->isEnemy())
		{
			const bool shot = shotHits(*target, bounds);
			bool melee = false;
			if (!shot && player == target && player->getMeleeAttack())
			{
				constexpr int reach = 30;
				const EntityRect blade {
					player->getFace() ? targetBox.x + targetBox.width : targetBox.x - reach,
					targetBox.y + targetBox.height / 2 - 20, reach, 40
				};
				melee = blade.overlaps(bounds);
			}

			if (shot || melee)
			{
				entity->getHealth() -= shot ? 1000 : 3;
				if (shot || entity->getHealth() <= 0) score += 50;
				if (entity->getHealth() <= 0)
				{
					entity->setActive(false);
					if (melee) drops.push_back(new Turkey(bounds.x, bounds.y));
					continue;
				}
			}

			if (player == target &&
				(((type == 28 || type == 30) && bounds.overlaps(targetBox)) || shotHits(*entity, targetBox)))
			{
				int& health = player->getHealth();
				health = health > 2 ? health - 2 : 0;
				if (player->getHealth() == 0)
				{
					player->setActive(false);
					break;
				}
			}
		}
		else if (player == target && bounds.overlaps(targetBox))
		{
			if (type == 40)
			{
				if (player->getHealth() < player->getMaxHealth()) ++player->getHealth();
				entity->setActive(false);
			}
			else if (type == 299)
				entity->getIsFree() = true;
			else if (type == 300)
			{
				player->addWeapon(entity->getFireArm());
				entity->setActive(false);
			}
		}
	}
	for (Entity* drop : drops) add(drop);
}
