#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "Renderer.h"
#include <iostream>
using namespace sf;

class Soldier : public DamagableEntity {

protected:
	Texture bodyIdleTexture;
	Texture legIdleTexture;
	Sprite bodyIdleSprite;
	Sprite legIdleSprite;

	float imageWidth;
	float imageHeight;
	float imageY;

public:

	virtual void update(float dt) = 0;
	virtual void render(int camX, int camY) = 0;
	virtual void handleInput() = 0;

};


class PlayerSoldier: public Soldier {
protected:
	int type; // 0 for marco 1 for tarma 2 for eri and 3 for fiolina 
	bool power;
	int powerMaxTime;
	int powerTime;
	float velocityX;
	float velocityY;
	bool isJumping;
	float speed;
	bool change;
	bool hitLeftEdge;
	bool hitRightEdge;
	


public:
	PlayerSoldier() {
	
		isJumping = false;
		speed = 5.0;
		power = false;
		powerTime = 0;
		powerMaxTime = 10;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 40;
		change = false;
		hitLeftEdge = false;
		hitRightEdge = false;
		
	}

	bool& getChange()  { return change; }

	void handleInput() {
		velocityX = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right) && !hitRightEdge )
			velocityX = speed;

		if (Keyboard::isKeyPressed(Keyboard::Left) && !hitLeftEdge)
			velocityX = -speed;
		if (Keyboard::isKeyPressed(Keyboard::Up) && !isJumping)
			velocityY = -400.0f;

		static bool zWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::Z)) {
			
			if (!zWasDown) {
				change = true;
				zWasDown = true;
			}
			else {
				zWasDown = false;  // for making z press only once
			}

		}

		// it iss forthe movement part

	}

	void update(float dt) {

		x += velocityX * dt;
		y += velocityY * dt;

		bodyIdleSprite.setPosition(x, y);
		legIdleSprite.setPosition(x, y + imageHeight + 11);

		


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		bodyIdleSprite.setPosition((float)screenX, (float)screenY);
		bodyIdleSprite.setPosition((float)screenX, (float)screenY);



		Renderer::window->draw(legIdleSprite);// should show the legs first then body t make the body appear above legs 
		Renderer::window->draw(bodyIdleSprite);
	}

	bool isOnGround() { return !isJumping; }

	int getType() const { return type; }

	bool& getLeftEdge() { return hitLeftEdge; }
	bool& getRightEdge() { return hitRightEdge; }
};


class Marco : public PlayerSoldier {
	
private:


public:
	Marco() {

		// protected data members initialization
		type = 0;
		power = false;
		powerMaxTime = 10;
		powerTime = 0;
		isJumping = false;
		speed = 180.0f;
		x = 640;
		y = 100;

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/marcoIdle.png");
		legIdleTexture.loadFromFile("Sprites/4x upscaled/marcoIdleLeg.png");

		
		// made all the characters the 4x one now only have to make them of medium size 
		// and bring consistency in it 

		imageWidth = 29.0;
		imageHeight = 28.0;
		imageY = 0.0;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));


		

		bodyIdleSprite.setScale(2.0f, 2.0f);
		legIdleSprite.setScale(2.0f, 2.0f);

		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 78);
		

	}



	

};

class Tarma : public PlayerSoldier {

private:

public:
	Tarma() {
		type = 1;
		power = false;
		powerMaxTime = 10;
		powerTime = 0;
		isJumping = false;
		speed = 100.0f;
		x = 640;
		y = 100;

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/tarmaIdle.png");
		legIdleTexture.loadFromFile("Sprites/4x upscaled/tarmaLeg.png");



		imageWidth = 125.0f;
		imageHeight = 117.0f;
		imageY = 0.0;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		legIdleSprite.setTextureRect(IntRect(0, 0, imageWidth - 34, imageHeight - 55));

		bodyIdleSprite.setScale(0.3625f, 0.448f);
		legIdleSprite.setScale(0.3625f, 0.448f);

		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 40);
		
	}
};


class Eri : public PlayerSoldier {

private:

public:
	Eri() {
		type = 2;
		power = false;
		powerMaxTime = 10;
		powerTime = 0;
		isJumping = false;
		speed = 100.0f;
		x = 640;
		y = 100;

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/eriIdle.png");
		legIdleTexture.loadFromFile("Sprites/4x upscaled/eriLegIdle.png");



		imageWidth = 125.0f;
		imageHeight = 117.0f;
		imageY = 0.0;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		legIdleSprite.setTextureRect(IntRect(0, 0, imageWidth - 34, imageHeight - 55));

		bodyIdleSprite.setScale(0.3625f, 0.448f);
		legIdleSprite.setScale(0.3625f, 0.448f);

		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 40);

	}
};


class Fiolina : public PlayerSoldier {

private:

public:
	Fiolina() {
		type = 3;
		power = false;
		powerMaxTime = 10;
		powerTime = 0;
		isJumping = false;
		speed = 100.0f;
		x = 640;
		y = 100;

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/fiolinaIdle.png");
		legIdleTexture.loadFromFile("Sprites/4x upscaled/eriLegIdle.png");



		imageWidth = 125.0f;
		imageHeight = 117.0f;
		imageY = 0.0;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		legIdleSprite.setTextureRect(IntRect(0, 0, imageWidth - 34, imageHeight - 55));

		bodyIdleSprite.setScale(0.3625f, 0.448f);
		legIdleSprite.setScale(0.3625f, 0.448f);

		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 40);

	}
};
