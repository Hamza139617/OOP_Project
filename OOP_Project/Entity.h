#pragma once
#include "Constants.h"
#include <vector>

class Level;


class Firearm;

class PlayerSoldier;

struct EntityRect
{
	int x, y, width, height;
	bool overlaps(const EntityRect& other)const
	{
		return x<other.x + other.width && x + width>other.x && y<other.y + other.height && y + height>other.y;
	}
};


class Entity
{
private:
	const Level* collisionLevel = nullptr;
	float remainderX = 0;
	float remainderY = 0;
	bool onGround = false;

protected:
	void moveWithTerrain(float dt, bool allowStep = false);
	const Level* getCollisionLevel() const { return collisionLevel; }
	bool advanceShot(float& shotX, float shotY, float speed, float dt, float range) const;

	int x, y, width, height, type;
	float velocityX, velocityY;
	bool active, facingRight;

	// default storage for virtual reference-returning getters to avoid
	// returning references to temporaries (undefined behavior).
	int defaultHealth;
	bool defaultIsFire;
	bool defaultInVehicle;
	bool defaultShowBullet;
	Firearm* df;
	bool defaultFree;
public:
    Entity() :x(0), y(0), width(16), height(16), type(0), velocityX(0.0f), velocityY(0.0f), active(true), facingRight(true),
		defaultHealth(0), defaultFree(false), defaultIsFire(false), defaultInVehicle(false), defaultShowBullet(false), df(nullptr) {}
	virtual ~Entity() {}
    virtual bool& getIsFire() { return defaultIsFire; }
	virtual void update(float dt) = 0;
	virtual  void render(int camX, int camY) = 0;
	virtual void bulletHit(int dmg, int right) {}
	virtual void addWeapon(Firearm* weapon) {}
	virtual Firearm* getFireArm() { return df; }
	virtual void flameHit(int dmg) {}
	virtual void collideWithPlayer(int indx) {}
	virtual void playerNearby(int indx) {}
	virtual bool isEnemy()const { return false; }
	virtual bool isPlayer()const { return false; }
	virtual bool isVehicle()const { return false; }
	virtual bool isProjectile()const { return false; }
	virtual bool isBoss()const { return false; }
	virtual void moveTowardPlayer(int x) {}
	virtual int getType() const { return type; }
	virtual bool getMeleeAttack() const { return true; }
	virtual bool& getIsFree() { return defaultFree; }
    virtual bool& getInVehicle()  { 
		return defaultInVehicle; }
	virtual void enterExit(PlayerSoldier* player) { return; }
	virtual PlayerSoldier* getPlayerSoldier() { return nullptr; }
    virtual bool& getShowBullet() { return defaultShowBullet; }
	

	virtual bool getFace() const { return true; }


	// this will help me in damage mechanism

	virtual int getBulletWidth() const { return 0; } // this is for the image width
	virtual int getBulletHeight() const { return 0; } // this is for the image height
	virtual int getBulletX() const { return 0; }
	virtual int getBulletY() const { return 0; }



	virtual int& getX() { return x; }
	virtual int getY()const { return y; }
	virtual int getW()const { return width; }
	virtual int getH()const { return height; }
	bool& isActive() { return active; }
	bool isFacingRight()const { return facingRight; }
	virtual bool checkOccupier() const { return true; }
    virtual int& getHealth() { return defaultHealth; }

	void setActive(bool x)
	{
		active = x;
	}
	void setVel(float x, float y)
	{
		velocityX = x; velocityY = y;
	}
	void setPos(int x, int y)
	{
		this->x = x; this->y = y;
		remainderX = remainderY = 0;
		onGround = false;
	}

	void setCollisionLevel(const Level* level) { collisionLevel = level; }
	void placeOnTerrain(const Level& level, int spawnX);
	bool tryPlace(const Level& level, int newX, int newY);
	bool isOnGround() const { return onGround; }

	float getSpeedX() const { return velocityX; }
	float getSpeedY() const { return velocityY; }

	void setSize(int w, int h)
	{
		width = w;
		height = h;
	}
	void setFacing(bool x) { facingRight = x; }
	void addVel(float x, float y)
	{
		velocityX += x; velocityY += y;
	}
	EntityRect getBounds()const
	{
		EntityRect r;
		r.x = x; r.y = y; r.width = width; r.height = height;
		return r;
	}
	void applyGravity(float x)
	{
		velocityY += GRAVITY * x;
		//y += (int)(speedY * x);
	}

};



class EntityManager
{

	private:
		std::vector<Entity*> entities;
		int score = 0;

public:
	EntityManager() = default;
	EntityManager(const EntityManager&) = delete;
	EntityManager& operator=(const EntityManager&) = delete;

	int getScore() const { return score; }

	Entity* getEntity(int i) {
		if (i >= 0 && i < getCount()) return entities[i];
		return nullptr;
	}

	~EntityManager() {
		
		for (int i = 0; i < getCount(); i++) {
			delete entities[i];
		}


	}

	void add(Entity* e) {
		entities.push_back(e);
	}

	void update(float dt, const Level* level);
	void remove(Entity* entity);

	void render(int camX, int camY) {

		for (int i = 0; i < getCount(); i++) {
			if (entities[i]->isActive()) entities[i]->render(camX, camY);
		}

	}

	void cleanup(const Entity* retained);

	int getCount() const { return static_cast<int>(entities.size()); }

};







class DamagableEntity:public Entity
{
protected:
	int health;
	int maxHealth;
	int damageState;
	float stateTimer;
public:
	DamagableEntity();
	virtual bool takeDamage(int dmg);
	void updateDamageState(float t);
	bool isDead()const;
	int getHealth()const;
	int getMaxHealth()const;
	int getDamageState()const;
	void setHealth(int hp);
	void heal(int hp);
};
