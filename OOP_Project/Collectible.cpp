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
	// Fruit and turkey use different source sizes. Keep the visible food aligned with its pickup box.
	const auto size = collectibleTexture.getSize();
	imageWidth = size.x ? float(size.x) : 1.f;
	imageHeight = size.y ? float(size.y) : 1.f;

	x = xC;
	y = yC;


	collectibleSprite.setTexture(collectibleTexture);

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
