#include"Entity.h"
#include <cstdlib>
#include<iostream>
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

