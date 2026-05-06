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
	virtual void handleInput(RenderWindow& window, float dt) = 0;

};


class PlayerSoldier: public Soldier {
protected:
	int type;
	bool power;
	int powerMaxTime;
	int powerTime;
	float velocityX;
	float velocityY;
	bool isJumping;
	float speed;


public:
	PlayerSoldier() {
		isJumping = false;
		speed = 5.0;
		power = false;
		powerTime = 0;
		powerMaxTime = 10;
	}

	bool isOnGround() { return !isJumping; }

};


class Marco : public PlayerSoldier {
	
private:


public:
	Marco() {

		// protected data members initialization
		type = 1;
		power = false;
		powerMaxTime = 10;
		powerTime = 0;
		isJumping = false;
		speed = 5.0f;


		bodyIdleTexture.loadFromFile("Sprites/gun/idle.png");
		legIdleTexture.loadFromFile("Sprites/leg/idle.png");



		imageWidth = 29.0;
		imageHeight = 28.0;
		imageY = 0.0;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setScale(2, 2);
		legIdleSprite.setScale(2, 2);

		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 68);
		

	}

	void handleInput(RenderWindow& window, float dt) {
		velocityX = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right))
			velocityX = speed;

		if (Keyboard::isKeyPressed(Keyboard::Left))
			velocityX = -speed;
		if (Keyboard::isKeyPressed(Keyboard::Up) && !isJumping)
			velocityY = -400.0f;
		
		// it iss forthe movement part

	}

	void update(float dt) {

		x += velocityX * dt;
		y += velocityY * dt;

		bodyIdleSprite.setPosition(x, y);
		legIdleSprite.setPosition(x, y + imageHeight );


	}

	void render(int camX, int camY ) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		bodyIdleSprite.setPosition((float)screenX, (float)screenY);
		bodyIdleSprite.setPosition((float)screenX, (float)screenY);


		Renderer::window->draw(bodyIdleSprite);
		Renderer::window->draw(legIdleSprite);
	}

};


