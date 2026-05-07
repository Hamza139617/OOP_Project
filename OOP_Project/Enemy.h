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
	int type;
	

public:




};



class EnemyAiState {

};

