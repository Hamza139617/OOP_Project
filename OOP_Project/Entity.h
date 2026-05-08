#pragma once
#include"Constants.h"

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
protected:
	int x, y, width, height, type;
	float velocityX, velocityY;
	bool active, facingRight;
public:
	Entity() :x(0), y(0), width(16), height(16), type(0), velocityX(0.0f), velocityY(0.0f), active(true), facingRight(true) {}
	virtual ~Entity() {}
	virtual void update(float dt) = 0;
	virtual  void render(int camX, int camY) = 0;
	virtual void bulletHit(int dmg, int right) {}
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
	

	int& getX() { return x; }
	int getY()const { return y; }
	int getW()const { return width; }
	int getH()const { return height; }
	bool isActive()const { return active; }
	bool isFacingRight()const { return facingRight; }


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
	}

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

	void applyMovement(float s)
	{
		x += (velocityX * s);
	}


};



class EntityManager
{

	private:
		Entity** entities;

		int count;
		int capacity;

public:
	EntityManager() {
		capacity = 64;
		count = 0;
		entities = new Entity * [capacity];
	}

	Entity* getEntity(int i) {
		if (i >= 0 && i < count) return entities[i];
		return nullptr;
	}

	~EntityManager() {
		
		for (int i = 0; i < count; i++) {
			delete entities[i];
		}

		delete[] entities;

	}

	void add(Entity* e) {
		if (count < capacity) {

			entities[count] = e;
			count++;
		}
	}

	void update(float dt) {

		

		for (int i = 0; i < count; i++) {

			if (entities[i]->isActive())
			entities[i]->update(dt);

			if (entities[i]->getType() >= 25 && entities[i]->getType() <= 29) {
				
				if (entities[0]->isActive()) {

					entities[i]->moveTowardPlayer(entities[0]->getX());

				}
				else if (entities[1]->isActive()) {

					entities[i]->moveTowardPlayer(entities[1]->getX());

				}
				else if (entities[2]->isActive()) {

					entities[i]->moveTowardPlayer(entities[0]->getX());

				}
				else if (entities[3]->isActive()) {

					entities[i]->moveTowardPlayer(entities[0]->getX());

				}

			}

		}

	}

	void render(int camX, int camY) {

		for (int i = 0; i < count; i++) {
			if (entities[i]->isActive()) entities[i]->render(camX, camY);
		}

	}

	void cleanup() {
		for (int i = 0; i < count; i++) {
			if (!entities[i]->isActive()) {
				delete entities[i];
				for (int j = i; j < count - 1; j++) 
					entities[j] = entities[j + 1];
					count--;
					i--;
				
			}
		}
	}

	int getCount() const { return count; }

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
