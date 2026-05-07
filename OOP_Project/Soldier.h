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
	float imageLegWidth;
	float imageLegHeight;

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
	bool knifeAttack; // for the knife attack
	int knifeFrame; // for the knifeFrame
	bool movingLeft;
	bool movingRight;
	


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
		knifeAttack = false;
		movingLeft = false;
		movingRight = false;
	}

	bool getMovingLeft() const { return movingLeft; }
	bool getMovingRight() const { return movingRight; }

	bool& getChange()  { return change; }

	void handleInput() {
		velocityX = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right)) {
			if(!hitRightEdge)
			velocityX = speed;

			movingRight = true;
			movingLeft = false;
			
		}
		else {
			movingRight = false;
		}
		

		if (Keyboard::isKeyPressed(Keyboard::Left) ) {
			if(!hitLeftEdge)
			velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}
		

		if (Keyboard::isKeyPressed(Keyboard::Up) && !isJumping)
			velocityY = -400.0f;

		static bool zWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::Z)) {
			
			if (!zWasDown) {
				change = true;
				zWasDown = true;
			}
			

		}
		else {
			zWasDown = false;  // for making z press only once
			
		}

		static bool kWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::K)) {

			if (!kWasDown) {
				knifeAttack = true;
				kWasDown = true;
			}

		}
		else {
			kWasDown = false;
		}



		// it iss forthe movement part

	}

	void meleeAttack() {

	}

	void update(float dt) {

		x += velocityX * dt;
		y += velocityY * dt;

		if (type >= 0 && type < 2) {
			bodyIdleSprite.setPosition(x, y);
			legIdleSprite.setPosition(x, y + 45);
		}
		else {
			bodyIdleSprite.setPosition(x, y);
			legIdleSprite.setPosition(x, y + 25);

		}


		if (knifeAttack) {
			
			meleeAttack();

			if (knifeFrame == 5) knifeAttack = false;
		}
		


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

		imageWidth = 115;
		imageHeight = 115;
		imageY = 0.0;

		float scaleX = 58.0f / imageWidth;
		float scaleY = 58.0f / imageHeight;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		bodyIdleSprite.setScale(scaleX, scaleY);

		
		imageLegWidth = 83.0f;
		imageLegHeight = 64.0f;
		
		legIdleSprite.setTextureRect(IntRect(0, 0, imageLegWidth, imageLegHeight));
		scaleX = 58.0f / (imageLegWidth + 20);
		scaleY = 58.0f / (imageLegHeight + 20);

		legIdleSprite.setScale(scaleX, scaleY);
		
		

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


		imageWidth = 113;
		imageHeight = 115;
		imageY = 0.0;

		float scaleX = 58.0f / imageWidth;
		float scaleY = 58.0f / imageHeight;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		bodyIdleSprite.setScale(scaleX, scaleY);


		imageLegWidth = 83.0f;
		imageLegHeight = 62.0f;

		legIdleSprite.setTextureRect(IntRect(0, 0, imageLegWidth, imageLegHeight));
		scaleX = 58.0f / (imageLegWidth + 20);
		scaleY = 58.0f / (imageLegHeight + 20);

		legIdleSprite.setScale(scaleX, scaleY);



		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 78);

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


		imageWidth = 127;
		imageHeight = 112;
		imageY = 0.0;

		float scaleX = 58.0f / imageWidth;
		float scaleY = 58.0f / imageHeight;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		bodyIdleSprite.setScale(scaleX, scaleY);


		imageLegWidth = 80.0f;
		imageLegHeight = 95.0f;

		legIdleSprite.setTextureRect(IntRect(0, 0, imageLegWidth, imageLegHeight));
		scaleX = 58.0f / (imageLegWidth + 20);
		scaleY = 58.0f / (imageLegHeight + 20);

		legIdleSprite.setScale(scaleX, scaleY);



		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 78);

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

		imageWidth = 111;
		imageHeight = 104;
		imageY = 0.0;

		float scaleX = 58.0f / imageWidth;
		float scaleY = 58.0f / imageHeight;

		bodyIdleSprite.setTexture(bodyIdleTexture);
		legIdleSprite.setTexture(legIdleTexture);

		bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		bodyIdleSprite.setScale(scaleX, scaleY);


		imageLegWidth = 80.0f;
		imageLegHeight = 95.0f;

		legIdleSprite.setTextureRect(IntRect(0, 0, imageLegWidth, imageLegHeight));
		scaleX = 58.0f / (imageLegWidth + 20);
		scaleY = 58.0f / (imageLegHeight + 20);

		legIdleSprite.setScale(scaleX, scaleY);



		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 78);

	}
};
