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

public:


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

		

	}

};
