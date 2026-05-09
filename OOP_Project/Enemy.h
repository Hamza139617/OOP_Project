#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "Renderer.h"
#include "Game.h"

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
	
	// set and get health already exists for enemy
	

};

class Undead : public Enemy {

protected:
	float velocityX;
	float velocityY;
	float speed;
	bool movingLeft;
	bool movingRight;

	float imageWidth;
	float imageHeight;
	int currentFrame;
	int maxFrame;
	float currentFrameDur;
	float maxFrameDur;

public:
	int getType() const { return type; }


		void moveTowardPlayer(int playerX) {

			if (playerX < x) {
				movingLeft = true;
				movingRight = false;

				velocityX = -speed;

			}
			else {
				movingRight = true;
				movingLeft = false;
				velocityX = speed;
			}




		}

		// this is how the zombie is going to be move

		void move(float dt) {

			currentFrameDur += dt;

			if (currentFrameDur >= maxFrameDur) {

				currentFrameDur = 0.0f;

				currentFrame++;

				if (currentFrame >= maxFrame) {

					currentFrame = 0;
					return;

				}

				bodySprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));

				if (movingLeft) {
					float scaleX = 80.0f / imageWidth;
					float scaleY = 80.0f / imageHeight;

					bodySprite.setScale(scaleX, scaleY);


				}
				else {
					float scaleX = 80.0f / imageWidth;
					float scaleY = 80.0f / imageHeight;

					bodySprite.setScale(-scaleX, scaleY);
				}

			}

		}
		



		void update(float dt) {

			move(dt);


			applyGravity(dt);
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


		int getW()const { return width; }
		int getH()const { return height; }

		int& getHealth() { return health; }




};

class Shooter : public Enemy {

protected:
	// 25 Rebel soldier, 26 shielded soldier, 27 bazooka soldier, 28 zombie , 29 martian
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
	float currentFrameDur; // for the duration of the current frame
	float maxFrameDur;

public:

	int getType() const { return type; }
	
	void moveTowardPlayer(int playerX) {

		if (playerX < x) {
			movingLeft = true;
			movingRight = false;

			velocityX = -speed;
			
		}
		else {
			movingRight = true;
			movingLeft = false;
			velocityX = speed;
		}

	


	}

	void move(float dt) {

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {

			currentFrameDur = 0.0f;

			currentFrame++;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;
				return;
			}


			if(type == 26)
				bodySprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));


			if( type == 28)
			bodySprite.setTextureRect(IntRect(currentFrame * imageWidth , 0, imageWidth - (currentFrame * 3), imageHeight));

			if(type == 25)
			bodySprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth-35, imageHeight));

			if (type == 27)
				bodySprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth - (2 * currentFrame), imageHeight));

			if (movingLeft) {

				float scaleX = 80.0f / imageWidth;
				float scaleY = 80.0f / imageHeight;

				bodySprite.setScale(scaleX, scaleY);


			}
			else {
				float scaleX = 80.0f / imageWidth;
				float scaleY = 80.0f / imageHeight;

				bodySprite.setScale(-scaleX, scaleY);

			}

		}
		

	}


	void update(float dt) {

		move(dt);


		applyGravity(dt);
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


	int getW()const { return width; }
	int getH()const { return height; }

	int& getHealth()  { return health; }
	
};

// this is the space for mummy 


class Mummy : public Undead {

private:


public:
	Mummy() {


		type = 30;
		speed = 70.0;
		velocityY = 0.0f;
		velocityX = 0.0f;
		width = 24;
		height = 80;
		movingLeft = false;
		movingRight = false;


		health = 10000;



		imageWidth = 165.409;
		imageHeight = 179;
		currentFrame = 0;
		maxFrame = 22;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.06f;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/mummy.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}



};


class Zombie : public Undead {

private:

public:

	Zombie() {
		type = 28;
		speed = 90.0;
		velocityY = 0.0f;
		velocityX = 0.0f;
		width = 24;
		height = 80;
		movingLeft = false;
		movingRight = false;
		

		health = 10000;



		imageWidth = 135;
		imageHeight = 157;
		currentFrame = 0;
		maxFrame = 14;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/zombieWalking.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);
		

	}

};




class rebelSoldier : public Shooter {

private:

public:

	rebelSoldier() {
		type = 25;
		speed = 90.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 80;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		health = 2;

		// working on the image

		imageWidth = 167;
		imageHeight = 144;
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.06f;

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
		type = 26;
		speed = 90.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 80;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		health = 5;

		// working on the image

		imageWidth = 130;
		imageHeight = 164;
		currentFrame = 0;
		maxFrame = 12;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.06f;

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
		type = 27;
		speed = 90.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 80;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		health = 2;


		// working on the image

		imageWidth = 174;
		imageHeight = 170;
		currentFrame = 0;
		maxFrame = 11;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.06f;


		// working on the sprite

		bodyIdleTexture.loadFromFile("Sprites/4x upscaled/bazookaSoldier.png");
		bodySprite.setTexture(bodyIdleTexture);
		bodySprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		bodySprite.setScale(scaleX, scaleY);



	}


};





class Martian : public Shooter {

private:

public:
	Martian() {
		type = 28;
		speed = 90.0;
		velocityX = 0.0f;
		velocityY = 0.0f;
		width = 24;
		height = 80;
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
		maxFrameDur = 0.06f;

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

