#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "Renderer.h"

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

class Shooter : public Enemy {

protected:
	int type;// 0 Rebel soldier, 1 shielded soldier, 2 bazooka soldier, 3 zombie , 4 martian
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
	
	void update(float dt) {

		//applyGravity(dt);
		velocityY += GRAVITY * dt;
		if (velocityY >= MAX_FALL)velocityY = MAX_FALL;
		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);
		if (y > SCREEN_H - height) {
			y = SCREEN_H - height;
			velocityY = 0;
			bodySprite.setPosition(x, y);
			
		}

	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		bodySprite.setPosition((float)screenX, (float)screenY);

		Renderer::window->draw(bodySprite);

	}

	int getType() const {
		return type;
	}




};


class rebelSoldier : public Shooter {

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
		health = 2;

		// working on the image

		imageWidth = 162;
		imageHeight = 144;
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/rebelSoldier.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}


};


class shieldedSoldier : public Shooter {

private:


public:
	shieldedSoldier() {
		type = 1;
		speed = 5.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 40;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		health = 5;

		// working on the image

		imageWidth = 144;
		imageHeight = 164;
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/shieldSoldier.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}


};

class bazookaSoldier : public Shooter {

private:

public:

	bazookaSoldier() {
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
		health = 2;


		// working on the image

		imageWidth = 192;
		imageHeight = 170;
		currentFrame = 0;
		maxFrame = 11;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;


		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/bazookaSoldier.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}


};



class Mummy : public Enemy {

};



class Martian : public Shooter {

private:

public:
	Martian() {
		type = 4;
		speed = 5.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 40;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		health = 5;


		// working on the image

		
		imageHeight = 175;
		currentFrame = 0;
		maxFrame = 16;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		imageWidth = 3640 / maxFrame;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/martian.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}


};



class EnemyAiState {


};

