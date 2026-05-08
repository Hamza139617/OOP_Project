#pragma once
#include<SFML/Graphics.hpp>
#include "Entity.h"
#include "Renderer.h"

using namespace sf;

class InteractableObject : public Entity {

protected:

	Texture objectTexture;
	Sprite objectSprite;

	float imageWidth;
	float imageHeight;

public:

	


};


class Pow : public InteractableObject {

private:

	// running texture details
	Texture freePrisoner;
	


	float velocityX;
	float velocityY;
	float speed;
	bool movingRight;

	float runningImageWidth;
	float runningImageHeight;
	int currentFrame;
	int maxFrame;
	float currentFrameDur;
	float maxFrameDur;

	float frameWidth;
	float frameHeight;

	bool isFree;




public:

	Pow() {

		speed = 90.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24; // kept the height a little more so that it may be on the surface
		height = 80;
		movingRight = false;

		isFree = false;


		// setting the images
		imageWidth = 119;
		imageHeight = 111;
		

		// for running 
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.06f;

		// sprite details

		objectTexture.loadFromFile("Sprites/4x upscaled/prisoner.png");
		objectSprite.setTexture(objectTexture);
		objectSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		objectSprite.setScale(scaleX, scaleY);

		freePrisoner.loadFromFile("Sprites/4x upscaled/freePrisoner.png");
		

		frameWidth = 121;
			frameHeight = 164;


		

		/*scaleX = 80.0f / frameWidth;
		scaleY = 80.0f / frameHeight;*/



		


	}

	bool getIsFree() {
		return isFree;
	}


	void update(float dt) {



		velocityY += GRAVITY * dt;
		if (velocityY >= MAX_FALL)velocityY = MAX_FALL;
		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);
		if (y > SCREEN_H - height) {
			y = SCREEN_H - height;
			velocityY = 0;
			objectSprite.setPosition(x, y);

		}

		if (isFree) {






		}


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		objectSprite.setPosition((float)screenX, (float)screenY);

		Renderer::window->draw(objectSprite);


	}

};