#include"Entity.h"
#include <cstdlib>
#include<iostream>
#include "Collectible.h"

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

void EntityManager::update(float dt) {

	// the first part is for calling the update functions of all the entities

	for (int i = 0; i < count; i++) {


		if (entities[i]->getType() == 40 && entities[i]->isActive()) {

			for (int j = 0; j < count; j++) {

				if ((entities[j]->getType() >= 0 && entities[j]->getType() <= 3) && entities[j]->isActive()) { // entity[j]-> represents the playable character


					int playerX = entities[j]->getX();
					int playerY = entities[j]->getY();
					int playerW = entities[j]->getW();
					int playerH = entities[j]->getH();


					EntityRect playerBox(playerX, playerY, playerW, playerH);

					EntityRect bulletBox(entities[i]->getX(), entities[i]->getY(), entities[i]->getW() + 10, entities[i]->getH() + 20);

					if (playerBox.overlaps(bulletBox)) {
						entities[j]->getHealth() += 1;

						entities[i]->isActive() = false;

					}



				}
			}

		}


		if (entities[i]->getType() == 299 && entities[i]->isActive()) {

			for (int j = 0; j < count; j++) {

				if ((entities[j]->getType() >= 0 && entities[j]->getType() <= 3) && entities[j]->isActive()) { // entity[j]-> represents the playable character


					int playerX = entities[j]->getX();
					int playerY = entities[j]->getY();
					int playerW = entities[j]->getW();
					int playerH = entities[j]->getH();


					EntityRect playerBox(playerX, playerY, playerW, playerH);

					EntityRect bulletBox(entities[i]->getX(), entities[i]->getY(), entities[i]->getW() + 10, entities[i]->getH() + 20);

					if (playerBox.overlaps(bulletBox)) {
						entities[i]->getIsFree() = true;

						

					}



				}
			}

		}

		if (entities[i]->getType() == 300 && entities[i]->isActive()) {

			for (int j = 0; j < count; j++) {

				if ((entities[j]->getType() >= 0 && entities[j]->getType() <= 3) && entities[j]->isActive()) { // entity[j]-> represents the playable character


					int playerX = entities[j]->getX();
					int playerY = entities[j]->getY();
					int playerW = entities[j]->getW();
					int playerH = entities[j]->getH();


					EntityRect playerBox(playerX, playerY, playerW, playerH);

					EntityRect bulletBox(entities[i]->getX(), entities[i]->getY(), entities[i]->getW() + 10, entities[i]->getH() + 20);

					if (playerBox.overlaps(bulletBox)) {
						entities[j]->addWeapon(entities[i]->getFireArm());
						entities[i]->isActive() = false;
						break;



					}



				}
			}

		}



		if ((((entities[i]->getType() >= 25 && entities[i]->getType() <= 30) || (entities[i]->getType() == 70 || entities[i]->getType() == 61 ) && entities[i]->isActive()))) {

			for (int j = 0; j < count; j++) {

				if (!entities[i]->isActive()) break;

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
							if (entities[i]->getHealth() <= 0) {

								Turkey *t= new Turkey(entities[i]->getX(), entities[i]->getY());
								add(t);
								
								score += 50;

								entities[i]->isActive() = false;
								break;
							}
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

						EntityRect attackBox(attackX, attackY, attackW + 200, attackH + 20);
						EntityRect enemyBox(enemyX, enemyY, enemyW, enemyH);

						if (attackBox.overlaps(enemyBox)) {

							entities[j]->getShowBullet() = false;

							entities[i]->getHealth() -= 1000;

							score += 50;

							if (entities[i]->getHealth() <= 0) entities[i]->isActive() = false;
						}



					}

					// writting the logic for sitting in the car
					if (entities[j]->getInVehicle()) {

						for (int t = 0; t < count; t++) {

							if ((entities[t]->getType() == 60 || entities[t]->getType() == 61) && entities[t]->isActive()) {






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

					if ((entities[i]->isActive()) && (entities[i]->getType() >= 25 && entities[i]->getType() <= 30)) {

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
									int playerW = entities[t]->getBulletWidth() + 40;
									int playerH = entities[t]->getBulletHeight() + 40;



									int attackX = playerX;
									int attackY = playerY;
									int attackW = entities[t]->getBulletWidth();
									int attackH = entities[t]->getBulletHeight();

									EntityRect attackBox(attackX, attackY, attackW + 20, attackH + 20);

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