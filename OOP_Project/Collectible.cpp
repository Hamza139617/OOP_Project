#include "Collectible.h"
#include "Renderer.h"
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace sf;

Turkey::Turkey(int xC, int yC) {
	type = 40;
	healthUnit = 0;

	collectibleTexture.loadFromFile("Sprites/4x upscaled/turkeyImage.png");
	imageWidth = 104;
	imageHeight = 132;

	x = xC;
	y = yC;


	collectibleSprite.setTexture(collectibleTexture);
	collectibleSprite.setTextureRect(IntRect(0, 0, (int)imageWidth, (int)imageHeight));

	float scaleX = 58.0f / imageWidth;
	float scaleY = 58.0f / imageHeight;

	collectibleSprite.setScale(scaleX, scaleY);
	collectibleSprite.setPosition((float)x, (float)y);

}

void Turkey::update(float dt) {
	// collectibles don't need logic yet
}

void Turkey::render(int camX, int camY) {
	int screenX = x - camX;
	int screenY = y - camY;
	collectibleSprite.setPosition((float)screenX, (float)screenY);
	if (Renderer::window) Renderer::window->draw(collectibleSprite);
}
