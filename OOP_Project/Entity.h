#pragma once
#include"Constants.h"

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
protected:
	int x, y, width, height, type;
	float velocityX, velocityY;
	bool active, facingRight;
public:
	Entity() :x(0), y(0), width(16), height(16), type(0), velocityX(0.0f), velocityY(0.0f), active(true), facingRight(true) {}
	virtual ~Entity() {}
	virtual bool& getIsFire() { bool temp; return temp; }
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
	virtual bool getMeleeAttack() const { return true; }
	virtual bool& getInVehicle()  { 
		bool temp = false;
		return temp; }
	virtual void enterExit(PlayerSoldier* player) { return; }
	virtual PlayerSoldier* getPlayerSoldier() { return nullptr; }
	virtual bool& getShowBullet() { bool temp = true; return temp; }
	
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
	virtual int& getHealth() {
		int temp = 3;
		return temp;
	}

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

		// the first part is for calling the update functions of all the entities

		for (int i = 0; i < count; i++) {

			if ((((entities[i]->getType() >= 25 && entities[i]->getType() <= 30) || (entities[i]->getType() == 70 || entities[i]->getType() == 61) && entities[i]->isActive()))) {

				for (int j = 0; j < count; j++) {

					if ((entities[j]->getType() >= 0 && entities[j]->getType() <= 3) && entities[j]->isActive()) { // entity[j]-> represents the playable character


						entities[i]->moveTowardPlayer(entities[j]->getX());


						


						if (entities[j]->getMeleeAttack()) {

							int enemyX = entities[i]->getX();
							int enemyY = entities[i]->getY();
							int enemyW = entities[i]->getW();
							int enemyH = entities[i]->getH();


							int playerX = entities[j]->getX();
							int playerY = entities[j]->getY();
							int playerW = entities[j]->getW();
							int playerH = entities[j]->getH();



							int attackW = 30;
							int attackH = 40;
							int attackX;
							int attackY = playerY + playerH / 2 - attackH / 2;

							if (entities[j]->getFace()) {
								attackX = playerX + playerW;
							}
							else {
								attackX = playerX - attackW;
							}

							EntityRect attackBox(attackX, attackY, attackW, attackH);
							EntityRect enemyBox(enemyX, enemyY, enemyW, enemyH);

							if (attackBox.overlaps(enemyBox)) {
								entities[i]->getHealth() -= 3;
								if (entities[i]->getHealth() <= 0) entities[i]->isActive() = false;
							}

						}

						// check if the bullet is out

						if (entities[j]->getShowBullet()) {


							int enemyX = entities[i]->getX();
							int enemyY = entities[i]->getY();
							int enemyW = entities[i]->getW();
							int enemyH = entities[i]->getH();


							int playerX = entities[j]->getBulletX();
							int playerY = entities[j]->getBulletY();
							int playerW = entities[j]->getBulletWidth();
							int playerH = entities[j]->getBulletHeight();



							int attackW = 20;
							int attackH = 20;
							int attackX;
							int attackY = playerY + playerH / 2 - attackH / 2;

							if (entities[j]->getFace()) {
								attackX = playerX + playerW;
							}
							else {
								attackX = playerX - attackW;
							}

							EntityRect attackBox(attackX, attackY, attackW, attackH);
							EntityRect enemyBox(enemyX, enemyY, enemyW, enemyH);

							if (attackBox.overlaps(enemyBox)) {
								
								entities[j]->getShowBullet() = false;

								entities[i]->getHealth() -= 3;

								if (entities[i]->getHealth() <= 0) entities[i]->isActive() = false;
							}



						}

						// writting the logic for sitting in the car
						if (entities[j]->getInVehicle()) {

							for (int t = 0; t < count; t++) {

								if ((entities[t]->getType() == 60  || entities[t]->getType() == 61) && entities[t]->isActive()) {



								


									int playerX = entities[j]->getX();
									int playerY = entities[j]->getY();
									int playerW = entities[j]->getW();
									int playerH = entities[j]->getH();

									EntityRect playerBox(playerX, playerY, playerW, playerH);

									EntityRect vehicleBox(
										entities[t]->getX(), entities[t]->getY(),
										entities[t]->getW(), entities[t]->getH()
									);

									if (playerBox.overlaps(vehicleBox)) {
										entities[t]->enterExit(entities[j]->getPlayerSoldier());
									
										if (entities[j]->getPlayerSoldier()) {
											entities[j]->getInVehicle() = false;
										}

									}


								}

							}

						}


						// writting the logic for the vehicles to apply damage on enemies


						for (int t = 0; t < count; t++) {

							if ((entities[t]->getType() == 60 || entities[t]->getType() == 61) && entities[t]->checkOccupier()) {

								// leveraging the concept of short circuit analysis 
								if (entities[t]->getShowBullet()) {


									int enemyX = entities[i]->getX();
									int enemyY = entities[i]->getY();
									int enemyW = entities[i]->getW();
									int enemyH = entities[i]->getH();


									int playerX = entities[t]->getBulletX();
									int playerY = entities[t]->getBulletY();
									int playerW = entities[t]->getBulletWidth();
									int playerH = entities[t]->getBulletHeight();



									int attackW = 20;
									int attackH = 20;
									int attackX;
									int attackY = playerY + playerH / 2 - attackH / 2;

									if (entities[t]->getFace()) {
										attackX = playerX + playerW;
									}
									else {
										attackX = playerX - attackW;
									}

									EntityRect attackBox(attackX, attackY, attackW, attackH);
									EntityRect enemyBox(enemyX, enemyY, enemyW, enemyH);

									if (attackBox.overlaps(enemyBox)) {

										entities[t]->getShowBullet() = false;

										entities[i]->getHealth() -= 3;

										if (entities[i]->getHealth() <= 0) entities[i]->isActive() = false;
									}



								}

								



							}

						}



						// the part of the playable character taking the damage of the enemy 


						// collisioin with the mummy and zombie

						if (entities[i]->getType() == 28 || entities[i]->getType() == 30) {

							int playerX = entities[j]->getX();
							int playerY = entities[j]->getY();
							int playerW = entities[j]->getW();
							int playerH = entities[j]->getH();

							EntityRect playerBox(playerX, playerY, playerW, playerH);

							EntityRect bulletBox(entities[i]->getX(), entities[i]->getY(), entities[i]->getW() + 10, entities[i]->getH() + 20);

							if (playerBox.overlaps(bulletBox)) {
								entities[j]->getHealth() -= 2;
								

								if (entities[j]->getHealth() < 0) entities[j]->setActive(false);
							}


						}


						// shooting of the shooters

						if (entities[i]->getIsFire()) {

							int playerX = entities[j]->getX();
							int playerY = entities[j]->getY();
							int playerW = entities[j]->getW(); 
							int playerH = entities[j]->getH();

							EntityRect playerBox(playerX, playerY, playerW, playerH);

							EntityRect bulletBox(entities[i]->getBulletX(), entities[i]->getBulletY(), entities[i]->getBulletWidth() + 10, entities[i]->getBulletHeight() + 20);

							if (playerBox.overlaps(bulletBox)) {
								entities[j]->getHealth() -= 2;
								entities[i]->getIsFire() = false;
								entities[i]->getShowBullet() = false;

								if (entities[j]->getHealth() < 0) entities[j]->setActive(false);
							}

						}


					}
				}

			}

			if (entities[i]->isActive())
			entities[i]->update(dt);

			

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
