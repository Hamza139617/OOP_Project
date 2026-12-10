
#pragma once
#include "Entity.h"
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace sf;

class Collectible : public Entity {

protected:
	Texture collectibleTexture;
	Sprite collectibleSprite;

	


	float imageWidth;
	float imageHeight;
	

public:
	
	int& getX() { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }


};


class Turkey : public Collectible {

private:
	int healthUnit;

	// WHEN		enemy dies pass x and y coordinate to the turkey sometimes 

public:
	Turkey(int xC, int yC, bool fruit = false);

	void update(float dt);
	void render(int camX, int camY);

	int& getX() { return x; }
	int getY() const { return y; }
	int getW() const { return width; }
	int getH() const { return height; }


};




