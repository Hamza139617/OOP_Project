#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
using namespace sf;

class Soldier : public DamagableEntity {

protected:
	Texture bodyIdleTexture;
	Sprite bodyIdleSprite;

	Texture legIdleTexture;
	Sprite legIdleSprite;

	bool isIdle;

	// image details
	float imageWidth;
	float imageHeight; // for the idle image
	float imageY;
	

public:
	virtual void handleInput(RenderWindow& window, float dt) = 0;
	virtual void update(float dt) = 0;
	virtual void render(RenderWindow& window) = 0;



};


class PlayerSoldier: public Soldier {
protected:
	int type;
	bool power;
	int powerMaxTime;
	int powerTime;


public:

};


class Marco : public PlayerSoldier {
	
private:


public:
	Marco() {
		bodyIdleTexture.loadFromFile("Sprites\gun\idle.png");
		legIdleTexture.loadFromFile("Sprites\leg\idle.png");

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

	}

	void update(float dt) {

	}

	void render(RenderWindow& window) {
		window.draw(bodyIdleSprite);
		window.draw(legIdleSprite);
	}

};
