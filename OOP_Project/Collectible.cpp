#include "Collectible.h"
#include "Renderer.h"
#include <SFML/Graphics.hpp>
#include <iostream>

using namespace sf;

Turkey::Turkey(int xC, int yC) {
	type = 40;
	healthUnit = 0;
	height = 40;
	width = 30;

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
	
	applyGravity(dt);
	velocityY += GRAVITY * dt;
	if (velocityY >= MAX_FALL)velocityY = MAX_FALL;

	x += (int)(velocityX * dt);
	y += (int)(velocityY * dt);
	if (y > SCREEN_H - height) {
		y = SCREEN_H - height;
		velocityY = 0;
		collectibleSprite.setPosition(x, y);

	}





}




void Turkey::render(int camX, int camY) {
	int screenX = x - camX;
	int screenY = y - camY;
	collectibleSprite.setPosition((float)screenX, (float)screenY);
	if (Renderer::window) Renderer::window->draw(collectibleSprite);
}
