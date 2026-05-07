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
	

};

class Infantry : public Enemy {

protected:
	int type;// 1 Rebel soldier, 2 shielded soldier, 3 bazooka soldier
	float velocityX;
	float velocityY;
	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;

	float imageWidth;
	float imageHeight;
	int currentFrame;
	int maxFrame;
	float currentFrameDur;
	float maxFrameDur;

public:
	



};


class rebelSoldier : public Infantry {

private:

public:

	rebelSoldier() {
		type = 0;
		speed = 5.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 40;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;


		// working on the image

		imageWidth = 144;
		imageHeight = 160;
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/rebelSoldier.png");


	}


};


class EnemyAiState {


};

