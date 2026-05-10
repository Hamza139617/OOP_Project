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

	int getX() const { return x; }
	int getY() const { return y; }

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
	bool wasFire = false;


	float imageWidth;
	float imageHeight;
	int currentFrame;
	int maxFrame;
	float currentFrameDur; // for the duration of the current frame
	float maxFrameDur;

	// this is for the fire texture
	Texture fireTexture;
	Texture bulletTexture;
	Sprite bulletSprite;		 // it is for the sprite of the buule t
	float fireImageWidth;
	float fireImageHeight;
	bool isFire;
	float bulletX;
	float bulletY;
	bool bulletShow; // for showing the bullet on screen
	float bulletImageWidth;
	float bulletImageHeight;
	float fireCurrentDur;
	float fireMaxDur;
	bool bulletOut; // for showing the bullet is out
	bool bulletDirection; // false for left and true for right 


public:

	int getType() const { return type; }


	// function for the fire mechanism

	
	
	void moveTowardPlayer(int playerX) {

		

		if (isFire) return;

		if (playerX < x) {
			movingLeft = true;
			movingRight = false;

			velocityX = -speed;

			if (x - playerX < 500) {
				isFire = true;
			}
			
			
		}
		else {
			movingRight = true;
			movingLeft = false;
			velocityX = speed;

			if (playerX - x < 500) isFire = true;
			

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

			if (type == 29)
				bodySprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth - (currentFrame * 4), imageHeight));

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


		if (isFire != wasFire) {
			currentFrame = 0;
			currentFrameDur = 0.0f;
			wasFire = isFire;
		}

		applyGravity(dt);
		velocityY += GRAVITY * dt;
		if (velocityY >= MAX_FALL)velocityY = MAX_FALL;

		if (!isFire) {
			x += (int)(velocityX * dt);
			


		}

		y += (int)(velocityY * dt);

		if (y > SCREEN_H - height) {
			y = SCREEN_H - height;
			velocityY = 0;
			bodySprite.setPosition(x, y);
			
		}

		
		if (isFire) {

			bodySprite.setTexture(fireTexture);
			bodySprite.setTextureRect(IntRect(0, 0, fireImageWidth, fireImageHeight));

			if (!movingRight) {

				float scaleX = 80.0f / fireImageWidth;
				float scaleY = 80.0f / fireImageHeight;

				bodySprite.setScale(scaleX, scaleY);
				bulletSprite.setScale(1, 1);

			}
			else {

				float scaleX = 80.0f / fireImageWidth;
				float scaleY = 80.0f / fireImageHeight;

				bodySprite.setScale(-scaleX, scaleY);
				bulletSprite.setScale(-1, 1);

			}

			if (!bulletShow) {
				bulletShow = true;
				bulletOut = true;
				

			}

			


		}
		else {
			
			
			bodySprite.setTexture(bodyIdleTexture);
			bulletShow = false;
			bulletOut = false;

				move(dt);
				
			

		}

		
		
	

		

	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		bodySprite.setPosition((float)screenX, (float)screenY);


		if (bulletShow && bulletOut) {

			if (movingRight) {
				bulletSprite.setPosition((float)screenX + 10, (float)screenY);
				bulletX = (float)screenX + 10;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = true;
			}
			else {

				bulletSprite.setPosition((float)screenX - 10, (float)screenY);
				bulletX = (float)screenX - 10;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = false;

			}

			bulletOut = false;

		}
		else if (bulletShow && ((bulletX < SCREEN_W && bulletX > 0) && (bulletY < SCREEN_H && bulletY > 0))) {

			if (bulletDirection) bulletX += 20;
			else bulletX -= 20;

			bulletSprite.setPosition(bulletX, bulletY);

		}
		else {
			bulletShow = false;
			isFire = false;
		}

		if (bulletShow) Renderer::window->draw(bulletSprite);

		Renderer::window->draw(bodySprite);

	}


	int getW()const { return width; }
	int getH()const { return height; }
	int& getX() { return x; }
	int getY() const { return y; }

	int& getHealth()  { return health; }

	int getBulletWidth() const { return bulletImageWidth; }

	int getBulletX() const { return bulletX; }
	int getBulletY() const { return bulletY; }

	bool& getIsFire() { return isFire; }
	bool& getShowBullet() { return bulletShow; }
	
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


		// firing mechanism for the rebelSoldier

		fireTexture.loadFromFile("Sprites/4x upscaled/rebelFire.png");


		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 191;
		fireImageHeight = 151;
		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 43;
		bulletImageHeight = 18;
		fireCurrentDur = 0.0f;
		fireMaxDur = 0.08f;

		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;

		// desiging the bullet sprite

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));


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

		fireTexture.loadFromFile("Sprites/4x upscaled/shieldedFire.png");


		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 153;
		fireImageHeight = 154;
		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 43;
		bulletImageHeight = 18;
		fireCurrentDur = 0.0f;
		fireMaxDur = 0.08f;

		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;

		// desiging the bullet sprite

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));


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

		fireTexture.loadFromFile("Sprites/4x upscaled/bazookaFire.png");


		bulletTexture.loadFromFile("Sprites/4x upscaled/specialBullet.png");
		fireImageWidth = 171;
		fireImageHeight = 146;
		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 40;
		bulletImageHeight = 40;
		fireCurrentDur = 0.0f;
		fireMaxDur = 0.08f;

		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;

		// desiging the bullet sprite

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));




	}


};





class Martian : public Shooter {

private:

public:
	Martian() {
		type = 29;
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



		fireTexture.loadFromFile("Sprites/4x upscaled/martianFire.png");


		bulletTexture.loadFromFile("Sprites/4x upscaled/specialBullet.png");
		fireImageWidth = 213;
		fireImageHeight = 152;
		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 40;
		bulletImageHeight = 40;
		fireCurrentDur = 0.0f;
		fireMaxDur = 0.08f;

		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;

		// desiging the bullet sprite

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));



	}


};



class EnemyAiState {


};

