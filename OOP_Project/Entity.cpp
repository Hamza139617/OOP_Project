#include"Entity.h"
#include <cstdlib>

DamagableEntity::DamagableEntity() :health(100), maxHealth(100), damageState(HEALTHY), stateTimer(0.0f) {}
bool DamagableEntity::takeDamage(int dmg)
{
	if (damageState == DEAD) // dead
	{
		return false;
	}
	if (stateTimer > 0.0f)
	{
		damageState += 1;
	}
	else
	{
		health -= dmg;
		if (health <= 0)
		{
			damageState = DEAD;
			active = false;
			return true;
		}
		stateTimer = 1.0f;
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


PerlinNoise::PerlinNoise(int seed = 42) :seed(seed)
{
	initPermutation();
}

void swap(int& a, int& b)
{
	int t = a; a = b; b = t;
}
void PerlinNoise::initPermutation()
{
	srand(seed);
	for (int i = 0; i < 256; i++)
	{
		p[i] = i;
	}
	for (int i = 255; i > 0; i--)
	{
		int j = rand() % (i + 1);
		swap(p[i], p[j]);
	}
	for (int i = 0; i < 256; i++)
	{
		p[256 + i] = p[i];
	}
}

double PerlinNoise::fade(double t)const
{
	return 6 * t * t * t * t * t - 15 * t * t * t * t + 10 * t * t * t;
}

double PerlinNoise::lerp(double a, double b, double t)const
{
	return a + t * (b - a);
}

double PerlinNoise::grad(int hash, double x, double y, double z)const
{
	int h = hash & 15;
	double u = h < 8 ? x : y;
	double v = h < 4 ? y : h == 12 || h == 14 ? x : z;
	return ((h & 1) ? -u : u) + ((h & 2) ? -v: v);
}

double PerlinNoise::noise(double x, double y, double z)const
{
	int cX = (int)x % 255;
	int cY = (int)y % 255;
	int cZ = (int)z % 255;
	x -= (int)x;
	y -= (int)y;
	z -= (int)z;

	double u = fade(x);
	double v = fade(y);
	double w = fade(z);

	int A = p[cX] + cY;
	int AA = p[A] + cZ;
	int AB = p[A + 1] + cZ;
	int B = p[cX + 1] + cY;
	int BA = p[B] + cZ;
	int BB = p[B + 1] + cZ;

	return lerp(
		lerp(
		lerp(grad(p[AA],x,y,z),grad(p[BA],x-1,y,z),u),
		lerp(grad(p[AB],x,y-1,z),grad(p[BB],x-1,y-1,z),u),
		v
	),
		lerp(
		lerp(grad(p[AA+1],x,y,z-1),grad(p[BA+1],x-1,y,z-1),u),
		lerp(grad(p[AB+1],x,y-1,z-1),grad(p[BB+1],x-1,y-1,z-1),u),
			v),
		w
		);
}