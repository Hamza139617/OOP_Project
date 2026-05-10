#pragma once

#include<SFML/Graphics.hpp>
#include"Constants.h"
#include"Entity.h"
#include"Renderer.h"
#include<iostream>
//class Projectile :public Entity
//{
//protected:
//	int damage;
//	bool expired;
//	bool usefulFire; //damages enemy if true and damages  player if false
//	float angle; //0=horizontal
//	int blastRad; //0=no explosion
//	static sf::Texture textures[8];
//	static bool texLoaded[8];
//
//
//
//	void drawSprite(int id, int cx, int cy, float scaleX = 1.f, float scaleY = 1.f)
//	{
//		if (!texLoaded[id])return;
//
//		int sx = x - cx;
//		int sy = y - cy;
//		if (sx + width<0 || sx>SCREEN_W)return;
//		if (sy + height<0 || sy>SCREEN_H)return;
//		sf::Sprite sp;
//		sp.setTexture(textures[id]);
//		sp.setScale(scaleX, scaleY);
//		sp.setPosition((float)sx, (float)sy);
//
//		if (Renderer::window)Renderer::window->draw(sp);
//	}
//public:
//	void loadTex(int id, const char* path)
//	{
//		if (!texLoaded[id])
//
//		{
//			textures[id].loadFromFile(path);
//			texLoaded[id] = true;
//		}
//	}
//
//	Projectile() :damage(0), expired(false), usefulFire(true), angle(0), blastRad(0)
//	{
//		active = true;
//	}
//
//	virtual ~Projectile() {}
//	virtual void  update(float t) = 0;
//	virtual void render(int cx, int cy) = 0;
//
//	virtual void onHit()
//	{
//		expired = true;
//		active = false;
//	}
//
//	bool isExpired()const { return expired; }
//	int getDamage()const { return damage; }
//	int getBlastRad()const { return blastRad; }
//	bool isUseful()const {
//		return  usefulFire;
//	}
//
//};
//sf::Texture Projectile::textures[8];
//bool Projectile::texLoaded[8] = {};
//
//class Bullet :public Projectile
//{
//	bool facingRight;
//public:
//	Bullet(int sx, int sy, float ang, bool right, int dmg) :facingRight(right)
//	{
//		x = sx;
//		y = sy;
//		angle = ang;
//		damage = dmg;
//		width = 8;
//		height = 4;
//		blastRad = 0;
//
//		float speed = 600.f;
//		float dir = right ? 1 : -1;
//		velocityX = dir * speed * cosf(angle); //float version of cosine, angle in rad
//		velocityY = -1 * speed * sinf(angle); //float version of sine, angle in rad
//
//
//	}
//
//	void update(float t)
//	{
//		x += (int)(velocityX * t);
//		y += (int)(velocityY * t);
//
//		if (x < -50 || x > SCREEN_W * 4 || y < -50 || y < SCREEN_H)
//		{
//			expired = true;
//		}
//	}
//
//	void render(int cx ,int cy)
//	{
//		drawSprite(TEX_BULLET, cx, cy);
//
//	}
//
//
//};
//
//
//
//class Rocket :public Projectile
//{
//	float lifetime;
//	bool facingRight;
//	sf::Sprite animSp;
//	float animTimer;
//	int animFrame;
//
//public:
//	Rocket(int sx, int sy, float ang, bool right) :lifetime(0), facingRight(right), animTimer(0), animFrame(00)
//	{
//		x = sx;
//		y = sy;
//		angle = ang;
//		damage = 5;
//		width = 16;
//		height = 8;
//		blastRad = 3;
//
//		float  speed = 350.f;
//		float dir = right ? 1 : -1;
//		velocityX = dir * speed * cosf(angle);
//		velocityY = -1 * speed * sinf(angle);
//
//
//	}
//
//	void update(float t)
//	{
//		x += (int)(velocityX * t);
//		y += (int)(velocityY * t);
//
//		if (lifetime > 5.f)expired = true;
//		if (x < -50 || x > SCREEN_W * 4 || y < -50 || y < SCREEN_H)
//		{
//			expired = true;
//		}
//	}
//
//	void render(int cx, int cy)
//	{
//		drawSprite(TEX_ROCKET, cx, cy);
//
//	}
//};
//
//class FlameParticle :public Projectile
//{
//	float lifetime;
//	float maxLife;
//	int frameW;
//
//public:
//	FlameParticle(int sx, int sy, bool right) :lifetime(0), maxLife(0), frameW(16)
//	{
//
//		x = sx;
//		y = sy;
//		damage = 0;
//		width = 16;
//		height = 16;
//		blastRad = 0;
//
//		float  speed = 180.f;
//		velocityX = right ? speed : -speed;
//		velocityY = -20.f;;
//	}
//
//	void update(float t)
//	{
//		lifetime + t;
//		x += (int)(velocityX * t);
//		y += (int)(velocityY * t);
//		velocityX *= 0.95f; 
//		if (lifetime >= maxLife)expired = true;
//	}
//
//	void render(int cx, int cy)
//	{
//		if (!texLoaded[TEX_FLAME])return;
//
//		int sx = x - cx;
//		int sy = x - cy;
//
//		float alpha = 1.f - (lifetime / maxLife);
//		sf::Sprite sp;
//		sp.setTexture(textures[TEX_FLAME]);
//		sp.setColor(sf::Color(255, 200, 200, (unsigned char)(alpha * 200)));
//		sp.setPosition((float)sx, (float)sy);
//		if (Renderer::window)Renderer::window->draw(sp);
//	}
//
//	float getLifeRatio()const { return lifetime / maxLife; }
//};
//
//


//class Projectile
//{
//	public:
//		sf::Sprite sp;
//	sf::Texture tex;
//	float vx, vy;
//	bool active;
//	int damage;
//	float x, y;
//
//	Projectile() :vx(0), vy(0), active(false), damage(0), x(0), y(0) {}
//};
class Weapons
{
protected:
	int hp;
	int fireRate;
	int type;
	int ammo;
	float meleeRange;
	int meleeCooldown;
	float angle;

	

	sf::Clock shotClock;
	sf::Clock meleeClock;

public:
	Weapons(int type, int ammo, int fireRate, float meleeRange, int meleeCooldown) :type(type), ammo(ammo), fireRate(fireRate), meleeRange(meleeRange), meleeCooldown(meleeCooldown), angle(0.f) {}
	virtual ~Weapons() {}

	virtual void fire() = 0;
	virtual void reload() = 0;
	virtual void startFiring() = 0;
	virtual void stopFiring() = 0;

	

	void setAngle(float a)
	{
		angle = a < 0.f ? 0.f : a>90.f ? 90.f : a;

	}

	float getAngle()const { return angle; }
	int getAmmo()const { return ammo; }
	int getType()const { return type; }
	bool hasAmmo()const { return ammo > 0; }
	

};

class Firearm :public Weapons
{
protected:
	
	int fireRate;
	float range;
public:
	Firearm(int type, int ammmo, int fireRate, float range, float meleeRange = 0, float meleeCooldown = 0) :Weapons(type, ammo, fireRate, meleeRange, meleeCooldown), fireRate(fireRate), range(range) {}
	virtual ~Firearm() {}

	virtual void startFiring() {}
	virtual void stopFiring() {}
	void reload() {}
};

class Pistol :public Firearm
{
	static const int DAMAGE;
	static const int FIRERATE;

	float shootInterval;

public:
	Pistol() :Firearm(0, -1, FIRERATE, 800.f), shootInterval(1.f / FIRERATE)
	{

	}
	void fire()
	{
		if (shotClock.getElapsedTime().asSeconds() < shootInterval)return;
		shotClock.restart();
	}

	void reload()
	{
		//never needed because infinite
	}

	void startFiring()
	{
		//handled in fire()
	}

	void stopFiring()
	{

	}

	
	
};
 const int Pistol::DAMAGE = 3;
 const int Pistol::FIRERATE = 4;

class HeavyMachineGun :public Firearm
{
	static const int DAMAGE;
	static const int FIRERATE;

	bool isFiring;
	float shootInterval;
public:
	HeavyMachineGun(int startAmmo = 100) :Firearm(1, startAmmo, FIRERATE, 900.f), isFiring(false), shootInterval(1.f / FIRERATE) {}
	void startFiring()
	{
		isFiring = true;
	}
	void stopFiring()
	{
		isFiring = false;
	}
	void fire()
	{
		if (!isFiring || ammo <= 0)return;
		if (shotClock.getElapsedTime().asSeconds() < shootInterval)return;;
		ammo--;
		shotClock.restart();
	}

	void reload()
	{

	}
	void addAmmo(int n)
	{
		ammo += n;
	}

};
 const int HeavyMachineGun::DAMAGE = 3;
const int HeavyMachineGun::FIRERATE = 8;






class RocketLauncher :public Firearm
{
	static const int DAMAGE;
	static const int BLAST_RADIUS;; //3 blocks

	int reloadTime;
	int blastRadius;
	bool isReloading;
public:
	RocketLauncher(int startAmmo = 5) :Firearm(2, startAmmo, 1, 01000.f)
	{
		reloadTime = 2;
		blastRadius = BLAST_RADIUS;
		isReloading = false;
	}
	void fire()
	{
		if (isReloading || ammo <= 0)return;
		ammo--;
		isReloading = true;
		shotClock.restart();
	}

	void reload()
	{
		if (isReloading && shotClock.getElapsedTime().asSeconds() >= reloadTime)
			isReloading = false;

	}

	void startFiring() {}
	void stopFiring() {}
	int getBlastRadius()const { return blastRadius; }
	bool getIsReloading()const { return isReloading; }

};
 const int RocketLauncher::DAMAGE = 5;
 const int RocketLauncher::BLAST_RADIUS = 3; //3 blocks

class FlameShot :public Firearm
{
	static const int LENGTH;
	static const int DAMAGE_RATE;//per second

	int damageRate;
	int length;
	bool isFiring;

	sf::Clock dmgClock;
public:
	FlameShot(int startAmmo = 50) :Firearm(3, startAmmo, 0, 300.f)
	{
		damageRate = DAMAGE_RATE;
		length = LENGTH;
		isFiring = false;
	}

	void fire()
	{
		if (!isFiring || ammo <= 0)return;
		if (dmgClock.getElapsedTime().asSeconds() >= 1.f)
		{
			ammo--;
			dmgClock.restart();
		}
	}
	void  startFiring()
	{
		if (ammo > 0)
		{
			isFiring = true;
		}

	}
	void  stopFiring()
	{
		if (ammo > 0)
		{
			isFiring = false;
		}
	}

	bool getIsFiring()const { return isFiring; }
	int getDamageRate()const { return damageRate; }
	void  reload() {}


};
 const int FlameShot::LENGTH = 5;
 const int FlameShot = 2;//per second

class LaserGun :public Firearm
{
	bool isInstantKill;
	bool fired;

public:
	LaserGun(int startAmmo = 10) :Firearm(4, startAmmo, 1, 9999.f)
	{
		isInstantKill = true;
		fired = false;

	}

	void fire()
	{
		if (ammo <= 0 || fired)return;
		fired = true;
		ammo--;
		shotClock.restart();
	}
	bool isBeamActive()const { return fired && shotClock.getElapsedTime().asSeconds() < 0.1f; }
	void startFiring() { fired = false; }
	void stopFiring() { fired = false; }

};



class Grenade :public Weapons
{
protected:
	int blastRad;//in blocks
	float  fuseTime;
	int greCount;
	int greDmg;

	bool inAir;
	bool exploded;
	float posX, posY, velX, velY;
public:
	Grenade(int type, int count, int dmg, int rad, float fuseT) :Weapons(type, count, 0, 0, 0)
	{
		blastRad = rad;
		fuseTime = fuseT;
		greCount = count;
		greDmg = dmg;
		inAir = false;
		exploded = false;
	}
	virtual~Grenade() {}
	virtual void explode() = 0;
	void fire()
	{
		//throwGrenade()
	}
	void reload() {}
	void startFiring() {}
	void stopFiring() {}

	bool isInAir()const { return inAir; }
	bool hasExploded()const { return exploded; }
	int getCount()const { return greCount; }
	int getDamage()const { return greDmg; }
	int getBlastRadius() { return blastRad; }
	void resetExplode()
	{
		exploded = false;;
	}
	void addGrenades(int n)
	{
		greCount += n;
	}


};


class HandGrenade :public Grenade
{
	static const int DAMAGE;
	static const int BLAST_BLOCKS;
	static const float FUSE;// = 2.f;

public:
	HandGrenade(int count = 10) :Grenade(0, count, DAMAGE, BLAST_BLOCKS, FUSE) {}
	void explode() {
	//animation
	}

	
};

 const int HandGrenade::DAMAGE = 20;
 const int HandGrenade = 3;
 const float HandGrenade = 2.f;

class FireBombGrenade :public Grenade
{
	static const int DAMAGE ;
	static const int BLAST_BLOCKS ;
	static const int POOL_RADIUS ;
	static const int POOL_DUR ;

	static const float FUSE;
	int firePoolTime;
	int firePoolRadius;
	bool poolActive;

	sf::Clock poolClock;
	sf::Clock explosionClock;

public:
	FireBombGrenade(int count = 0) :Grenade(1, count, DAMAGE, BLAST_BLOCKS, FUSE)
	{
		firePoolTime = POOL_DUR;
		firePoolRadius = POOL_RADIUS;
		poolActive = false;

	}

	void explode()
	{
		//animation
		explosionClock.restart();
		//fire pool spawning
	}

	bool isPoolActive()const
	{
		return poolActive && poolClock.getElapsedTime().asSeconds() < firePoolTime;
	}
};
const float FireBombGrenade::FUSE = 99.f;
 const int FireBombGrenade::DAMAGE = 20;
 const int FireBombGrenade::BLAST_BLOCKS = 3;
 const int FireBombGrenade::POOL_RADIUS = 3;
 const int FireBombGrenade::POOL_DUR = 10;
