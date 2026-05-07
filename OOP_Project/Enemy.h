#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"

using namespace sf;

#include "Entity.h"



class Enemy : public DamagableEntity {

	// the enemy is going to be storing enemyAistate

protected:
	Texture bodyIdleTexture;
	Sprite bodySprite;


	float imageWidth;
	float imageHeight;
	float imageY;

public:

	virtual void update(float dt) = 0;
	virtual void render(int camX, int camY) = 0;
	virtual void handleInput() = 0;

};

class Infantry : Enemy {

protected:
	int type;// 1 Rebel soldier, 2 shielded soldier, 3 bazooka soldier
	float velocityX;
	float velocityY;
	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;

public:
	



};


class rebelSoldeir : public Infantry {

private:

public:

	rebelSoldier(int type) : type(type) {

		speed = 5.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 40;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;





	}


};


class EnemyAiState {


};

