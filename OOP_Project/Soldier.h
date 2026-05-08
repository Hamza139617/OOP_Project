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


	// runing details
	Texture runningTexture;
	float runningImageWidth;
	float runningImageHeight;
	int currentRunningFrame;
	int maxRunningFrame;
	float runningFrameDur;
	float runningFrameMax;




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
/*	float velocityX;
	float velocityY;*/
	bool isJumping;
	float speed;
	bool change;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;
	bool face;


	float knifeFrameWidth;
	float knifeFrameHeight; // frames for the knife
	

	// this iss the for the knife animation of the character
	Texture knifeTexture;
	Sprite knifeSprite;
	bool knifeAttack; // for the knife attack
	int knifeFrameCurrent; // for the knifeFrame
	float knifeTime;
	float knifeTimeDur;
	int knifeFrameMax;
	bool hasRun; // for showing has run once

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
		height = 86;
		change = false;
		hitLeftEdge = false;
		hitRightEdge = false;
		knifeAttack = false;
		movingLeft = false;
		movingRight = false;

		face = false; // face basically means the direction in which it is facing 

		hasRun = false;

		knifeAttack = false;
		knifeFrameCurrent = 0;
		knifeTime = 0.0f;
		knifeTimeDur = 0.1f;
		knifeFrameMax = 5;

		knifeFrameWidth = 0.0f;
		knifeFrameHeight = 0.0f;

		runningFrameDur = 0.0;
		runningFrameMax = 0.1f;

	}

	bool getMovingLeft() const { return movingLeft; }
	bool getMovingRight() const { return movingRight; }
	int& getX() { return x; }
	bool& getIsJumping() { return isJumping; }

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
			if(!hitLeftEdge  )
			velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}
		
		
		if (Keyboard::isKeyPressed(Keyboard::Up) && !isJumping) {
			velocityY = -500.0f;
			isJumping = true;
		}
		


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

			if (!kWasDown) {//
				knifeAttack = true;
				kWasDown = true;
				knifeTime = 0.0f;
				knifeFrameCurrent = 0;
			}

		}
		else {
			kWasDown = false;
		}



		// it iss forthe movement part

	}

	void meleeAttack(float dt) {

		knifeTime += dt;

		if (knifeTime >= knifeTimeDur + 0.1) {
			knifeTime = 0.0f;
			
			if (knifeFrameCurrent >= knifeFrameMax) {
				knifeFrameCurrent = 0;
				knifeAttack = false;
				return;
			}

			if(knifeFrameCurrent <3)
			knifeSprite.setTextureRect(IntRect(knifeFrameCurrent * knifeFrameWidth, 0, knifeFrameWidth , knifeFrameHeight));
			else 			knifeSprite.setTextureRect(IntRect(knifeFrameCurrent * knifeFrameWidth, 0, knifeFrameWidth + knifeFrameCurrent * 40, knifeFrameHeight));


			knifeFrameCurrent++;
		}


	}

	void update(float dt) {

		applyGravity(dt);
		if (velocityY > MAX_FALL)velocityY = MAX_FALL;

		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);
		/*if (y > SCREEN_H - height)
		{
			y = SCREEN_H - height;
			velocityY = 0;
			isJumping = false;
		}*/

		


		if (type >= 0 && type < 2) {
			bodyIdleSprite.setPosition(x, y);
			legIdleSprite.setPosition(x, y + 45);
		}
		else {
			bodyIdleSprite.setPosition(x, y);
			legIdleSprite.setPosition(x, y + 25);

		}


		if (knifeAttack) {
			
			meleeAttack(dt);

			
		}

		
		if (movingRight || movingLeft) {

			hasRun = true;

			runningFrameDur += dt;

			if (legIdleSprite.getTexture() != &runningTexture) legIdleSprite.setTexture(runningTexture);


			if (runningFrameDur >= runningFrameMax) {

				runningFrameDur = 0.0f;

				currentRunningFrame++;

				if (currentRunningFrame >= maxRunningFrame) {
					currentRunningFrame = 0;
					
				}

				

				legIdleSprite.setTextureRect(IntRect(currentRunningFrame * runningImageWidth, 0, runningImageWidth, runningImageHeight));

				float scaleX = 64.0f / runningImageWidth;
				float scaleY = 54.0f / runningImageHeight;

				if (movingRight) { legIdleSprite.setScale(scaleX, scaleY);
				
				scaleX = 58.0f / imageWidth;
				scaleY = 58.0f / imageHeight;

				bodyIdleSprite.setScale(scaleX, scaleY);

				face = true; // means right 

				}
				if (movingLeft) {
					legIdleSprite.setScale(-scaleX, scaleY);


					scaleX = 64.0f / imageWidth;
					scaleY = 54.0f / imageHeight;

					bodyIdleSprite.setScale(-scaleX, scaleY);

					face = false; // means left

				}
			}

		}
		else {
			legIdleSprite.setTexture(legIdleTexture);
			legIdleSprite.setTextureRect(IntRect(0, 0, imageLegWidth, imageLegHeight));

			
			float scaleX = 58.0f / (imageLegWidth + 20);
			float scaleY = 58.0f / (imageLegHeight + 20);

			if (!face && hasRun)
				legIdleSprite.setScale(-scaleX, scaleY);
			else legIdleSprite.setScale(scaleX, scaleY);
		
			
		}
		


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;


		bodyIdleSprite.setPosition((float)screenX, (float)screenY);
		
		
		if (type < 2) {
			if (movingRight)
				legIdleSprite.setPosition((float)screenX - 10, (float)screenY + 43);
			else if (movingLeft)legIdleSprite.setPosition((float)screenX + 10, (float)screenY + 43);
			else legIdleSprite.setPosition((float)screenX, (float)screenY + 43);
		}
		else {
			if (movingRight)
				legIdleSprite.setPosition((float)screenX - 10, (float)screenY + 30);
			else if (movingLeft)legIdleSprite.setPosition((float)screenX + 10, (float)screenY + 30);
			else legIdleSprite.setPosition((float)screenX, (float)screenY + 30);

		}
		
		

		

			Renderer::window->draw(legIdleSprite);// should show the legs first then body t make the body appear above legs 

			if (knifeAttack) {


			float	scaleX = 58.0f / knifeFrameWidth;
			float	scaleY = 58.0f / knifeFrameHeight;

			if (face)
				knifeSprite.setScale(scaleX, scaleY); // knife scale
			else knifeSprite.setScale(-scaleX, scaleY);
				

				if (type < 2) {

					knifeSprite.setPosition((float)screenX, (float)screenY);
				
				}
				else {
					knifeSprite.setPosition((float)screenX, (float)screenY - 20);
				}
				Renderer::window->draw(knifeSprite);

			}

			else {

				Renderer::window->draw(bodyIdleSprite);

			}
		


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


		// textures for the knife 

		knifeTexture.loadFromFile("Sprites/4x upscaled/marcoKnife.png");

		// textur for the running 

		runningTexture.loadFromFile("Sprites/4x upscaled/marcoRunning.png");

		currentRunningFrame = 0;
		runningImageWidth = 105;
		runningImageHeight = 78;
		runningFrameMax = 0.1f;
		maxRunningFrame = 6;



		knifeFrameWidth = 112;
		knifeFrameHeight = 112;

		

		

		knifeSprite.setTexture(knifeTexture);
		
		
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
		
		// setting all the scales 

		scaleX = 58.0f / knifeFrameWidth;
		scaleY = 58.0f / knifeFrameHeight;

		knifeSprite.setScale(scaleX, scaleY); // knife scale
		knifeSprite.setTextureRect(IntRect(0, 0, knifeFrameWidth, knifeFrameHeight));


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

		knifeTexture.loadFromFile("Sprites/4x upscaled/tarmaKnife.png");


		knifeFrameWidth = 132;
		knifeFrameHeight = 112;


		runningTexture.loadFromFile("Sprites/4x upscaled/tarmaRunning.png");

		currentRunningFrame = 0;
		runningImageWidth = 151.5;
		runningImageHeight = 79;
		runningFrameMax = 0.1f;
		maxRunningFrame = 6;




		knifeSprite.setTexture(knifeTexture);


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

		scaleX = 58.0f / knifeFrameWidth;
		scaleY = 58.0f / knifeFrameHeight;

		knifeSprite.setScale(scaleX, scaleY); // knife scale
		knifeSprite.setTextureRect(IntRect(0, 0, knifeFrameWidth, knifeFrameHeight));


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

		height = 79; // height should be less for females becaus they are short 

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/eriIdle.png");
		legIdleTexture.loadFromFile("Sprites/4x upscaled/eriLegIdle.png");

		knifeTexture.loadFromFile("Sprites/4x upscaled/eriKnife.png");


		knifeFrameWidth = 105;
		knifeFrameHeight = 169;


		runningTexture.loadFromFile("Sprites/4x upscaled/fiolinaRunning.png");

		currentRunningFrame = 0;
		runningImageWidth = 108;
		runningImageHeight = 104;
		runningFrameMax = 0.1f;
		maxRunningFrame = 6;




		knifeSprite.setTexture(knifeTexture);





		knifeSprite.setTexture(knifeTexture);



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


	scaleX = 58.0f / knifeFrameWidth ;
	/*	scaleY = 58.0f / knifeFrameHeight;*/

		knifeSprite.setScale(scaleX, scaleX); // knife scale
		knifeSprite.setTextureRect(IntRect(0, 0, knifeFrameWidth, knifeFrameHeight));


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

		knifeTexture.loadFromFile("Sprites/4x upscaled/fiolinaKnife.png");


		knifeFrameWidth = 113;
		knifeFrameHeight = 165;


		height = 79;




		knifeSprite.setTexture(knifeTexture);


		runningTexture.loadFromFile("Sprites/4x upscaled/fiolinaRunning.png");

		currentRunningFrame = 0;
		runningImageWidth = 108;
		runningImageHeight = 104;
		runningFrameMax = 0.1f;
		maxRunningFrame = 6;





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

		scaleX = 58.0f / (knifeFrameWidth - 6);

		knifeSprite.setScale(scaleX, scaleX); // knife scale
		knifeSprite.setTextureRect(IntRect(0, 0, knifeFrameWidth, knifeFrameHeight));



		bodyIdleSprite.setPosition(20, 40);
		legIdleSprite.setPosition(20, 78);

	}
};
