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

	// bulllet texture
	
	Texture bulletTexture;
	Sprite bulletSprite;
	bool isFire;
	float bulletX;
	float bulletY;
	bool bulletShow; // for showing the bullet on screen
	float bulletImageWidth;
	float bulletImageHeight;
	bool bulletOut; // for showing the bullet is out
	bool bulletDirection; // false for left and true for right 
	bool face;
	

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

	int getBulletX() const { return bulletX; }
	int getBulletY() const { return bulletY; }

	bool& getShowBullet() { return bulletShow; }
	int getBulletWidth() const { return bulletImageWidth; }
	int getBulletHeight() const { return bulletImageHeight; }

	bool getFace() const { return face; }

	// this is the base structure of the vehicle class

};


class GroundVehicle : public Vehicle {

protected:

	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;
	bool hasRun;
	bool grounded;

public:
	GroundVehicle() {

		currentFrame = 0;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;
		direction = 0;

		face = false;
		hasRun = false;

		occupier = nullptr; // initially no one is going to be sitting in the car

		height = 120;
		grounded = false;
		speed = 180.0f;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		active = false;

	}
	bool isGrounded()const { return grounded; }
	void setGrounded(bool g) { grounded = g; }
	int& getX()  { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }

	bool checkOccupier() const {

		if (occupier) return true;
		else return false;

	}

	void enterExit(PlayerSoldier* player) {

		if (occupier == nullptr ) {
			occupier = player;
			active = true;
			player->setActive(false);

		}
		else {
			occupier->setActive(true);

			occupier = nullptr;
			
			
		}

		

	}

	void handleInput() {

		velocityX = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right) && occupier != nullptr ) {
			if (!hitRightEdge)
				velocityX = speed;

			movingRight = true;
			movingLeft = false;
			
		}
		else {
			movingRight = false;
		}

		if (Keyboard::isKeyPressed(Keyboard::Left) && occupier != nullptr ) {
			if (!hitLeftEdge)
				velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}

		static bool eWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::E) && occupier != nullptr) {

			if (!eWasDown) {


				occupier->setActive(true);
				occupier = nullptr;

			}

		}

		static bool xWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::X) && occupier != nullptr ) {

			if (!xWasDown && !bulletShow) {
				isFire = true;
				xWasDown = true;
				bulletShow = true;
				bulletOut = true;
			}

		}
		else {
			xWasDown = false;
		}

		

	}

	void move( float dt ) {

		hasRun = true;

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {
			currentFrameDur = 0.0f;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;
				
			}

			vehicleSprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));

			float scaleX = 140.0f / imageWidth;
			float scaleY = 140.0f / imageHeight;


			if (movingLeft) { vehicleSprite.setScale(-scaleX, scaleY); 
			face = false;
			}
			else {
				vehicleSprite.setScale(scaleX, scaleY);
				face = true;
			}
			currentFrame++;
		}


	}

	


	void update(float dt) {

		if (!grounded)
			velocityY += GRAVITY * dt;
		else
			velocityY = 0;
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

			if (face)
				vehicleSprite.setScale(scaleX, scaleY);
			else vehicleSprite.setScale(-scaleX, scaleY);
		}


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y  - camY;
		int screeny = (y + (height / 2)) - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		vehicleSprite.setPosition((float)screenX, (float)screenY);

		

		Renderer::window->draw(vehicleSprite);

		// rendiring the bullet


		if (bulletShow && bulletOut) {

			if (face) {
				bulletSprite.setPosition((float)screenX + 10, (float)screeny);
				bulletX = (float)screenX + 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = true;
				bulletSprite.setScale(1.5, 1.5);
			}
			else {
				bulletSprite.setPosition((float)screenX - 10, (float)screeny);
				bulletX = (float)screenX - 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = false;

				bulletSprite.setScale(-1.5, 1.5);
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
		}

		if (bulletShow) Renderer::window->draw(bulletSprite);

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

		
		bulletTexture.loadFromFile("Sprites/metalSlugBullet.png");
		bulletSprite.setTexture(bulletTexture);



		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 51;
		bulletImageHeight = 17;


		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;


		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));

	}


};

class AerialVehicle : public Vehicle {

protected:


	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;
	bool hasRun;
	bool inAir;

public:

	AerialVehicle() {

		currentFrame = 0;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;
		direction = 0;
		inAir = false;

		face = false;
		hasRun = false;

		occupier = nullptr; // initially no one is going to be sitting in the car

		height = 120;

		speed = 180.0f;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		active = false;

	}

	int& getX() { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }

	bool checkOccupier() const {

		if (occupier) return true;
		else return false;

	}

	void enterExit(PlayerSoldier* player) {

		if (occupier == nullptr) {
			occupier = player;
			active = true;
			player->setActive(false);

		}
		else {
			occupier->setActive(true);

			occupier = nullptr;


		}



	}

	void handleInput() {

		velocityX = 0.0f;

		if(occupier != nullptr )
		velocityY = 0.0f;

		if (Keyboard::isKeyPressed(Keyboard::Right) && occupier != nullptr) {
			if (!hitRightEdge)
				velocityX = speed;

			movingRight = true;
			movingLeft = false;

		}
		else {
			movingRight = false;
		}

		if (Keyboard::isKeyPressed(Keyboard::Left) && occupier != nullptr) {
			if (!hitLeftEdge)
				velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}

		if (Keyboard::isKeyPressed(Keyboard::Up) && occupier != nullptr) {

			velocityY = -speed;


		}
		

		if (Keyboard::isKeyPressed(Keyboard::Down) && occupier != nullptr) {

			velocityY += speed;

		}


		static bool eWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::E) && occupier != nullptr ) {

			if (!eWasDown) {


				occupier->setActive(true);
				occupier = nullptr;

			}

		}

		static bool xWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::X) && occupier != nullptr) {

			if (!xWasDown && !bulletShow) {
				isFire = true;
				xWasDown = true;
				bulletShow = true;
				bulletOut = true;
			}

		}
		else {
			xWasDown = false;
		}



	}

	void move(float dt) {

		hasRun = true;

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {
			currentFrameDur = 0.0f;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;

			}

			vehicleSprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));

			float scaleX = 140.0f / imageWidth;
			float scaleY = 140.0f / imageHeight;


			if (movingLeft) {
				vehicleSprite.setScale(-scaleX, scaleY);
				face = false;
			}
			else {
				vehicleSprite.setScale(scaleX, scaleY);
				face = true;
			}
			currentFrame++;
		}


	}




	void update(float dt) {
           
		if(occupier == nullptr )
		applyGravity(dt);

		if(occupier == nullptr )
		if (velocityY > MAX_FALL)velocityY = MAX_FALL;

		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);

		vehicleSprite.setPosition(x, y);

		// all the attack functions





		// all the movement functions
		float scaleX = 140.0f / imageWidth;
		float scaleY = 140.0f / imageHeight;


		if (movingLeft) {
			vehicleSprite.setScale(-scaleX, scaleY);
			face = false;
		}
		else if(movingRight){
			vehicleSprite.setScale(scaleX, scaleY);
			face = true;
		}



		
			vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		

			if (face)
				vehicleSprite.setScale(scaleX, scaleY);
			else vehicleSprite.setScale(-scaleX, scaleY);
		
			


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;
		int screeny = (y + (height / 2)) - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		vehicleSprite.setPosition((float)screenX, (float)screenY);



		Renderer::window->draw(vehicleSprite);

		// rendiring the bullet


		if (bulletShow && bulletOut) {

			if (face) {
				bulletSprite.setPosition((float)screenX + 10, (float)screeny);
				bulletX = (float)screenX + 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = true;
				bulletSprite.setScale(1.5, 1.5);
			}
			else {
				bulletSprite.setPosition((float)screenX - 10, (float)screeny);
				bulletX = (float)screenX - 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = false;

				bulletSprite.setScale(-1.5, 1.5);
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
		}

		if (bulletShow) Renderer::window->draw(bulletSprite);

	}

	int getType() const { return type; }




};



class EnemyVehicle : public Vehicle {

protected:

	float speed;
	bool hitLeftEdge;
	bool hitRightEdge;
	bool movingLeft;
	bool movingRight;

    bool hasRun;



public:

	EnemyVehicle() {

		currentFrame = 0;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;
		direction = 0;

		face = false;
		hasRun = false;

		occupier = nullptr; // initially no one is going to be sitting in the car

		height = 120;

		speed = 180.0f;
		hitLeftEdge = false;
		hitRightEdge = false;
		movingLeft = false;
		movingRight = false;
		active = false;

	}

	void moveTowardPlayer(int playerX) {



		if (bulletShow) return;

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

		hasRun = true;

		currentFrameDur += dt;

		if (currentFrameDur >= maxFrameDur) {
			currentFrameDur = 0.0f;

			if (currentFrame >= maxFrame) {
				currentFrame = 0;

			}

			vehicleSprite.setTextureRect(IntRect(currentFrame * imageWidth, 0, imageWidth, imageHeight));

			float scaleX = 140.0f / imageWidth;
			float scaleY = 140.0f / imageHeight;


			if (type == 70) {


				scaleX = 220.0f / imageWidth;
				scaleY = 220.0f / imageHeight;

			}


			if (!movingLeft) {



				vehicleSprite.setScale(-scaleX, scaleY);
				face = false;
			}
			else {
				vehicleSprite.setScale(scaleX, scaleY);
				face = true;
			}
			currentFrame++;
		}


	}



	void update(float dt) {

		applyGravity(dt);

		if (velocityY > MAX_FALL)velocityY = MAX_FALL;

		x += (int)(velocityX * dt);
		y += (int)(velocityY * dt);

		if (isFire && !bulletShow) {

			bulletShow = true;
			bulletOut = true;
			velocityX = 0;

		}

		if (!isFire) {

			// place for restoration of the movement
		}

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

			if (type == 70) {


				 scaleX = 220.0f / imageWidth;
				 scaleY= 220.0f / imageHeight;

			}


			if (face)
				vehicleSprite.setScale(scaleX, scaleY);
			else vehicleSprite.setScale(-scaleX, scaleY);
		}


	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;
		int screeny = (y + (height / 2)) - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;

		vehicleSprite.setPosition((float)screenX, (float)screenY);



		Renderer::window->draw(vehicleSprite);

		// rendiring the bullet


		if (bulletShow && bulletOut) {

			if (!face) {
				bulletSprite.setPosition((float)screenX + 10, (float)screeny);
				bulletX = (float)screenX + 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = true;
				bulletSprite.setScale(1, 1);
			}
			else {
				bulletSprite.setPosition((float)screenX - 10, (float)screeny);
				bulletX = (float)screenX - 60;
				bulletY = (float)screenY + (height / 2);
				bulletDirection = false;

				bulletSprite.setScale(-1, 1);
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
		}

		if (bulletShow) Renderer::window->draw(bulletSprite);

	}





	int& getX() { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }
	bool& getIsFire() { return isFire; }

	int getBulletX() const { return bulletX; }
	int getBulletY() const { return bulletY; }
	int getBulletWidth() const { return bulletImageWidth; }
	int getBulletHeight() const { return bulletImageHeight; }

	bool checkOccupier() const {

		if (occupier) return true;
		else return false;

	}

	int getType() const { return type; }

	virtual void handleInput() {

	}


};



class Bradley : public EnemyVehicle {

private:

	


public:
	Bradley() {

		type = 70;
		speed = 60.0f;
		velocityY = 0.0f;
		velocityX = 0.0f;
		width = 50;
		height = 130;
		movingLeft = false;
		movingRight = false;

		health = 30;

		vehicleTexture.loadFromFile("Sprites/4x upscaled/bradleyMoving.png");
		vehicleSprite.setTexture(vehicleTexture);
		vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

		

		imageWidth = 333;
		imageHeight = 218;
		currentFrame = 0;
		maxFrame = 4;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		float scaleX = 80.0f / imageWidth;
		float scaleY = 80.0f / imageHeight;

		vehicleSprite.setScale(scaleX, scaleY);

		bulletTexture.loadFromFile("Sprites/4x upscaled/flyingTaraMissile.png");
		isFire = false;
		bulletX = 0;
		bulletY = 0;
		bulletShow = false; // decides if the bullet is going to be shown or not
		bulletImageHeight = 40;
		bulletImageWidth = 128;
		bulletOut = false; // tells that a fresh bullet was fired
		bulletDirection = false; 

		//desinging the bullet 

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));

	}

};


class Iron : public EnemyVehicle {

private:


public:

	Iron() {

		type = 70;
		speed = 60.0f;
		velocityY = 0.0f;
		velocityX = 0.0f;
		width = 50;
		height = 200;
		movingLeft = false;
		movingRight = false;

		health = 30;

		vehicleTexture.loadFromFile("Sprites/4x upscaled/ironMoving.png");
		vehicleSprite.setTexture(vehicleTexture);
		vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));



		imageWidth = 181;
		imageHeight = 114;
		currentFrame = 0;
		maxFrame = 4;
		currentFrameDur = 0.0f;
		maxFrameDur = 0.08f;

		float scaleX = 220.0f / imageWidth;
		float scaleY = 220.0f / imageHeight;

		vehicleSprite.setScale(scaleX, scaleY);

		bulletTexture.loadFromFile("Sprites/4x upscaled/flyingTaraMissile.png");
		isFire = false;
		bulletX = 0;
		bulletY = 0;
		bulletShow = false; // decides if the bullet is going to be shown or not
		bulletImageHeight = 40;
		bulletImageWidth = 128;
		bulletOut = false; // tells that a fresh bullet was fired
		bulletDirection = false;

		//desinging the bullet 

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));

	}


};






class slugFlyer : public AerialVehicle {

private:




public:
	slugFlyer() {

		vehicleTexture.loadFromFile("Sprites/slugFlyer.png");
		vehicleSprite.setTexture(vehicleTexture);

		x = 400;
		y = 100;

		type = 61;

		imageWidth = 1584.0f;
		imageHeight = 933.0f;
		

		float scaleX = 140.0f / imageWidth;
		float scaleY = 140.0f / imageHeight;

		vehicleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		vehicleSprite.setScale(scaleX, scaleY);


		bulletTexture.loadFromFile("Sprites/4x upscaled/flyingTaraMissile.png");
		bulletSprite.setTexture(bulletTexture);



		isFire = false; // for showing if fired
		bulletX = 0;
		bulletY = 0;
		bulletShow = false;
		bulletImageWidth = 51;
		bulletImageHeight = 17;


		bulletOut = false; // that the bullet is just fired 
		bulletDirection = false;


		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));

	}


};
