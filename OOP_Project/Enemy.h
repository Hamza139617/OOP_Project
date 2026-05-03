#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
using namespace sf;



class Enemy : public DamagableEntity {

	//The enemy is going to be stroing the EnemyAiState
protected:

	Texture bodyTexture;
	Sprite bodySprite;
	bool isIdle;
	float speed;
	


public:

	



};


class EnemyAiState {

};

