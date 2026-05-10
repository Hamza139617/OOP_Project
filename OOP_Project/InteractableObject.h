#pragma once
#include<SFML/Graphics.hpp>
#include "Entity.h"
#include "Renderer.h"
#include "Weapon.h"
#include <cstdlib>

using namespace sf;

class InteractableObject : public Entity {

protected:

	Texture objectTexture;
	Sprite objectSprite;

	float imageWidth;
	float imageHeight;

public:

	virtual void update(float dt) {}
	virtual void render(int camX, int camY) {}
	


};


class Pow : public InteractableObject {

private:

	// running texture details
	Texture freePrisoner;
	


	float velocityX;
	float velocityY;
	float speed;
	bool once;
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
		type = 299;
		speed = 200.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24; // kept the height a little more so that it may be on the surface
		height = 60;
		movingRight = false;

		once = true;

		isFree = false;


		// setting the images
		imageWidth = 105;
		imageHeight = 111;
		

		// for running 
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.09f;

		// sprite details

		objectTexture.loadFromFile("Sprites/4x upscaled/prisoner.png");
		objectSprite.setTexture(objectTexture);
		objectSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 50.0f / imageWidth;
		float scaleY = 50.0f / imageHeight;

		objectSprite.setScale(scaleX, scaleY);

		freePrisoner.loadFromFile("Sprites/4x upscaled/freePrisoner.png");
		

		frameWidth = 100;
			frameHeight = 164;


		

		/*scaleX = 80.0f / frameWidth;
		scaleY = 80.0f / frameHeight;*/



		


	}

	bool& getIsFree() {
		return isFree;
	}
	void move(float dt) {

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {

			currentFrameDur = 0.0f;

			currentFrame++;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;
				
			}

			objectSprite.setTextureRect(IntRect(currentFrame * frameWidth, 0, frameWidth, frameHeight));
		

			

				float scaleX = 50.0f / imageWidth;
				float scaleY = 50.0f / imageHeight;

				objectSprite.setScale(-scaleX, scaleY);


			
			

		}


	}


	void update(float dt) {

		if (isFree) {
			velocityX = speed;
			velocityY = 5;
			
		}


		velocityY += GRAVITY * dt;
		if (velocityY >= MAX_FALL)velocityY = MAX_FALL;
		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);
		if (y > SCREEN_H - height) {
			y = SCREEN_H - height;
			velocityY = 0;
			objectSprite.setPosition(x, y);

		}

		if (x >= 2000) active = false;

		if (isFree) {

			
		

			if (once) {

				objectSprite.setTexture(freePrisoner);
				objectSprite.setTextureRect(IntRect(0, 0, frameWidth, frameHeight));
				
				once = false;
			}

			move(dt);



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

// weapons to use 



/* 

heavy machine gun
rocket launcher
flameshot
laser gun



*/

class Supply : public InteractableObject {

private:

	int num;
	Firearm* firearm;


public:

	Supply(int xC,int yC) {

		type = 300;
		height = 40;
		width = 30;

		objectTexture.loadFromFile("Sprites/4x upscaled/supply.png");

		imageWidth = 130;
		imageHeight = 114;

		objectSprite.setTexture(objectTexture);

		objectSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 70.0f / imageWidth;
		float scaleY = 70.0f / imageHeight;

		objectSprite.setScale(scaleX, scaleY);
		x = xC;
		y = yC;

		objectSprite.setPosition(x, y);

		
		num = (rand() % 500);

		if (num >= 0 && num <= 100) {

			firearm = new HeavyMachineGun();

		}
		else if (num >= 101 && num <= 200) {

			firearm = new RocketLauncher();

		}
		else if (num >= 201 && num <= 300) {

			firearm = new FlameShot();

		}
		else if (num >= 301 && num <= 400) {

			firearm = new LaserGun();

		}
		else if (num >= 401 && num <= 499) {
			firearm = new RocketLauncher();

		}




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

	}

	

	Firearm* getFireArm() { return firearm; }


	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		objectSprite.setPosition((float)screenX, (float)screenY);

		Renderer::window->draw(objectSprite);


	}

};