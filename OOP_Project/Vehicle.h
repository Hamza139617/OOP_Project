#pragma once
#include <SFML/Graphics.hpp>
#include "Entity.h"
#include "Soldier.h"
using namespace sf;



class Vehicle : public DamagableEntity{

protected:
	Texture vehicleTexture;
	Sprite vehicleSprite;
	PlayerSoldier* occupier;

	// looks 
	float imageWidth;
	float imageHeight;
	int currentFrame;
	int maxFrame;
	float currentFrameDur;
	float maxFrameDur;
	int direction; // 1 for left and 2 for right



public:
	virtual void update(float dt) = 0;
	virtual void render(int camX, int camY) = 0;
	virtual void handleInput() = 0;

	// this is the base structure of the vehicle class

};


class GroundVehicle : public Vehicle {

protected:

	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;


public:
	GroundVehicle() {

		currentFrame = 0;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;
		direction = 0;

		occupier = nullptr; // initially no one is going to be sitting in the car

		height = 120;

		speed = 180.0f;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		active = false;

	}

	int& getX()  { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }

	bool checkOccupier() const {

		if (occupier) return true;
		else return false;

	}

	void enterExit(PlayerSoldier* player) {

		//if (occupier == nullptr ) {
		//	occupier = player;
		//	active = true;
		//}
		//else {
		//	occupier = nullptr;
		//	active = false;
		//}

		if (player->getInVehicle()) {
			occupier = player;
			active = true;
		}
		else {
			occupier = nullptr;
			
		}

	}

	void handleInput() {

		velocityX = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right)) {
			if (!hitRightEdge)
				velocityX = speed;

			movingRight = true;
			movingLeft = false;
		}
		else {
			movingRight = false;
		}

		if (Keyboard::isKeyPressed(Keyboard::Left)) {
			if (!hitLeftEdge)
				velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}

		

	}

	void move( float dt ) {

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {
			currentFrameDur = 0.0f;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;
				
			}

			vehicleSprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));

			float scaleX = 140.0f / imageWidth;
			float scaleY = 140.0f / imageHeight;


			if (movingLeft) vehicleSprite.setScale(-scaleX, scaleY);
			else vehicleSprite.setScale(scaleX, scaleY);

			currentFrame++;
		}


	}


	void update(float dt) {

		applyGravity(dt);

		if (velocityY > MAX_FALL)velocityY = MAX_FALL;

		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);

		vehicleSprite.setPosition(x, y);

		// all the attack functions

		// all the movement functions

		if (movingLeft || movingRight) {
			move(dt);
		}
		else {
			vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

			float scaleX = 140.0f / imageWidth;
			float scaleY = 140.0f / imageHeight;

			vehicleSprite.setScale(scaleX, scaleY);

		}


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		vehicleSprite.setPosition((float)screenX, (float)screenY);

		Renderer::window->draw(vehicleSprite);

	}

	int getType() const { return type; }



};


class MetalSlug : public GroundVehicle {

private:




public:
	MetalSlug() {

		vehicleTexture.loadFromFile("Sprites/metal_slug_forward.png");
		vehicleSprite.setTexture(vehicleTexture);

		x = 400;
		y = 100;

		type = 60; 

		 imageWidth = 62.75f;
		imageHeight = 55.0f;
		maxFrame = 4;

		float scaleX = 140.0f / imageWidth;
		float scaleY = 140.0f / imageHeight;
		
		vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		vehicleSprite.setScale(scaleX, scaleY);

	}


};

