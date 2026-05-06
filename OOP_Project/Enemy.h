#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"

using namespace sf;

#include "Entity.h"



class Enemy : public DamagableEntity {

	//The enemy is going to be stroing the EnemyAiState
protected:

    sf::Texture bodyTexture;
	sf::Sprite bodySprite;
	bool isIdle;
	float speed;
	


public:
	
	



};


class EnemyAiState {

};

