#pragma once
#include "Entity.h"
#include <SFML/Graphics.hpp>
#include "Constants.h"
#include <iostream>


using namespace sf;

class Collectible : public Entity {

protected:
	Texture collectibleTexture;
	Sprite collectibleSprite;


	float imageWidth;
	float imageHeight;
	

public:
	


};


class Turkey : public Collectible {

private:
	int healthUnit;

	// WHEN		enemy dies pass x and y coordinate to the turkey sometimes 

public:
	Turkey(int xC, int yC) {
		type = 40;
		healthUnit;

		collectibleTexture.loadFromFile("Sprites/4x upscaled/turkeyImage.png");
		imageWidth = 104;
		imageHeight = 132;

		x = xC;
		y = yC;


		collectibleSprite.setTexture(collectibleTexture);
		collectibleSprite.setTextureRect(IntRect(0, 0, imageWidth, imageHeight));
		
		float scaleX = 58.0 / imageWidth;
		float scaleY = 58.0 / imageHeight;

		collectibleSprite.setScale(scaleX, scaleY);
		collectibleSprite.setPosition(x, y);

	}

};


