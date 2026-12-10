#include "Collectible.h"
#include "Renderer.h"
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace sf;

Turkey::Turkey(int xC, int yC, bool fruit) {
	type = fruit ? 41 : 40;
	healthUnit = 0;
	height = 40;
	width = 30;

	collectibleTexture.loadFromFile(fruit ? "Sprites/4x upscaled/fruit.png" : "Sprites/4x upscaled/turkeyImage.png");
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
	
	applyGravity(dt);

	if (velocityY >= MAX_FALL)velocityY = MAX_FALL;

	moveWithTerrain(dt);





}




void Turkey::render(int camX, int camY) {
	int screenX = x - camX;
	int screenY = y - camY;
	collectibleSprite.setOrigin(imageWidth / 2.f, imageHeight);
	collectibleSprite.setPosition(screenX + width / 2.f, screenY + height);
	collectibleSprite.setScale(float(width) / imageWidth, float(height) / imageHeight);
	if (Renderer::window) Renderer::window->draw(collectibleSprite);
}
