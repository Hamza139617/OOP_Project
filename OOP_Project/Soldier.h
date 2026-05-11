#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "Renderer.h"
#include "Weapon.h"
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



	// this is for the fire texture
	Texture fireTexture;
	Texture bulletTexture;
	Sprite bulletSprite;
	Texture machineGunTexture;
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

	float machineHeight;
	float machineWidth;


	// load the all texture sprite bool for the fire check and also 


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
	Firearm** weapon;
	int weaponCount;
	int currentWeapon;
	int grenadeCount;

	bool face;
	bool inVehicle;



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
	bool heavyGun;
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
		heavyGun = false;
		width = 24;
		height = 86;
		change = false;
		weaponCount = 0;
		currentWeapon = -1;//pistol
		grenadeCount = 10;
		hitLeftEdge = false;
		hitRightEdge = false;
		knifeAttack = false;
		movingLeft = false;
		movingRight = false;
		inVehicle = false; // showing if the player is in vehicle

		face = false; // face basically means the direction in which it is facing 

		hasRun = false;

		weapon = new Firearm*[5];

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



	void addWeapon(Firearm* newWeapon) {

		if (weaponCount >= 5) return;
		weapon[weaponCount] = newWeapon;
		weaponCount++;

		if (newWeapon->getType()) {

			heavyGun = true;

		}

	}

	void nextWeapon()
	{
		if (weaponCount == 0)
		{
			currentWeapon = -1;
			return;
		}
		currentWeapon = (currentWeapon + 1) % weaponCount;

	}

	int getAmmo()const
	{
		if (currentWeapon < 0 || currentWeapon >= weaponCount)return -1;
		if (!weapon[currentWeapon])return -1;
		return weapon[currentWeapon]->getAmmo();
	}

	bool getMovingLeft() const { return movingLeft; }
	bool getMovingRight() const { return movingRight; }
	bool getFace() const {return face;}
	int& getX() { return x; }

	bool& getShowBullet() {return bulletShow;}

	bool& getIsJumping() { return isJumping; }
	PlayerSoldier* getPlayerSoldier() {
		return this;
	}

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
		

		if (Keyboard::isKeyPressed(Keyboard::Left)) {
			if(!hitLeftEdge  )
			velocityX = -speed;

			movingLeft = true;
			movingRight = false;
		}
		else {
			movingLeft = false;
		}
		
		
		if (Keyboard::isKeyPressed(Keyboard::Up) && !isJumping  ) {
			velocityY = -500.0f;
			isJumping = true;
		}
		
		static bool xWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::X)) {
			if (!xWasDown && !bulletShow) {
				isFire = true;
				xWasDown = true;
			}
			
		}
		else {
			xWasDown = false;
		}

		static bool eWasDown = false;
		if (Keyboard::isKeyPressed(Keyboard::E)) {

			if (!eWasDown) {
				
				inVehicle = !inVehicle;

				eWasDown = true;
			}
			else {
				eWasDown = false;
			}

			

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

	bool& getInVehicle()  { return inVehicle; }

	void firePistol(float dt){
	
		fireCurrentDur += dt;

		if (fireCurrentDur >= fireMaxDur) {

			isFire = false;
			fireCurrentDur = 0;
			return;
		}


		bodyIdleSprite.setTexture(fireTexture);
		bodyIdleSprite.setTextureRect(IntRect(0, 0, fireImageWidth, fireImageHeight));

		// bullet animation part

		bulletSprite.setTexture(bulletTexture);
		bulletSprite.setTextureRect(IntRect(0, 0, bulletImageWidth, bulletImageHeight));
		
/*
		float bulletScaleX = 58.0f / bulletImageWidth;
		float bulletScaleY = 58.0f / bulletImageHeight;*/


		if (face) {
			float scaleX = 58.0f / fireImageWidth;
			float scaleY = 58.0f / fireImageHeight;

			bodyIdleSprite.setScale(scaleX, scaleY);
			bulletSprite.setScale(1, 1);



		}
		else {
			
			float scaleX = 58.0f / fireImageWidth;
			float scaleY = 58.0f / fireImageHeight;

			bodyIdleSprite.setScale(-scaleX, scaleY);
			bulletSprite.setScale(-1, 1);

		}

		bulletShow = true;
		bulletOut = true;

		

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
		
		if (isFire) firePistol(dt); // function for pisol mechanism
		

		if (!isFire && !knifeAttack && !(movingRight || movingLeft )) {

			bodyIdleSprite.setTexture(bodyIdleTexture);
			bodyIdleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));

			float scaleX = 58.0f / imageWidth;
			float scaleY = 58.0f / imageHeight;

			if (face && hasRun) bodyIdleSprite.setScale(scaleX, scaleY);
			else  if ((!face && !hasRun)) bodyIdleSprite.setScale(scaleX, scaleY);
			else bodyIdleSprite.setScale(-scaleX, scaleY);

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
		


		if (heavyGun) {

			bodyIdleSprite.setTexture(machineGunTexture);
			bodyIdleSprite.setTextureRect(IntRect(0, 0, machineHeight, machineWidth));
			float scaleX = 65.0f / machineWidth;
			float scaleY = 65.0f / machineHeight;

			if (face && hasRun) bodyIdleSprite.setScale(scaleX, scaleY);
			else  if ((!face && !hasRun)) bodyIdleSprite.setScale(scaleX, scaleY);
			else bodyIdleSprite.setScale(-scaleX, scaleY);


		}

	}

	void render(int camX, int camY) {

		int screenX = x - camX;
		int screenY = y - camY;

		if (screenX + width < 0 || screenX > SCREEN_W) return;
		if (screenY + height < 0 || screenY > SCREEN_H) return;


		bodyIdleSprite.setPosition((float)screenX, (float)screenY);

		// for the bullet rendering

		

		if (bulletShow && bulletOut) {
			
			if (face) {
				bulletSprite.setPosition((float)screenX + 10, (float)screenY);
				bulletX = (float)screenX + 10;
				bulletY = (float)screenY + (height/ 2);
				bulletDirection = true;
			}
			else {
				bulletSprite.setPosition((float)screenX - 10, (float)screenY);
				bulletX = (float)screenX - 10;
				bulletY = (float)screenY + (height/ 2);
				bulletDirection = false;
			}

			bulletOut = false;
		}
		else if (bulletShow && ((bulletX < SCREEN_W && bulletX > 0) && (bulletY < SCREEN_H && bulletY > 0 )) ){
			if (bulletDirection) bulletX += 20;
			else bulletX -= 20;

			bulletSprite.setPosition(bulletX , bulletY);

		}
		else {
			bulletShow = false;
		}
		
		if(bulletShow) Renderer::window->draw(bulletSprite); 

			// till here we had the bullet rendering part 
		
		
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

	 int getW()const { return width; }
	 int getH()const { return height; }

	 int& getHealth() { return health; }

	bool getMeleeAttack() const { return knifeAttack; }

	int getBulletWidth() const { return bulletImageWidth; }

	int getBulletX() const { return bulletX; }
	int getBulletY() const { return bulletY; }

	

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
		machineGunTexture.loadFromFile("Sprites/4x upscaled/marcoMachinegun.png");

		machineHeight = 107;
		machineWidth = 147;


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



		// firing mechanism

		fireTexture.loadFromFile("Sprites/4x upscaled/marcoFire.png");
		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 208;
		fireImageHeight = 91;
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

		health = 10000;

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
		speed = 180.0f;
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




		fireTexture.loadFromFile("Sprites/4x upscaled/tarmaFire.png");
		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 202;
		fireImageHeight = 87;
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


		machineGunTexture.loadFromFile("Sprites/4x upscaled/tarmaMachineGun.png");

		machineHeight = 107;
		machineWidth = 147;

		health = 1000;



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
		speed = 180.0f;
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



		fireTexture.loadFromFile("Sprites/4x upscaled/eriFire.png");
		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 51;
		fireImageHeight = 19;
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


		machineGunTexture.loadFromFile("Sprites/eriMachineGun.png");

		machineHeight = 27;
		machineWidth = 41;

		health = 1000;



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
		speed = 180.0f;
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


		fireTexture.loadFromFile("Sprites/4x upscaled/fioFire.png");
		bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
		fireImageWidth = 141;
		fireImageHeight = 75;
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


		machineGunTexture.loadFromFile("Sprites/4x upscaled/fiolinaMachineGun.png");

		machineHeight = 104;
		machineWidth = 155;

		health = 1000;



	}
};
