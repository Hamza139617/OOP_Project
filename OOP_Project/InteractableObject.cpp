#include "InteractableObject.h"
#include "Renderer.h"
#include "Weapon.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>

namespace {
const std::array<sf::IntRect, 12> PrisonerRunFrames {{
	{19, 0, 132, 162}, {163, 0, 136, 162}, {311, 0, 116, 162}, {439, 0, 84, 162},
	{535, 0, 76, 162}, {623, 0, 92, 162}, {727, 0, 120, 162}, {859, 0, 100, 162},
	{971, 0, 88, 162}, {1071, 0, 88, 162}, {1171, 0, 120, 162}, {1303, 0, 132, 162}
}};
}

void InteractableObject::render(int camX, int camY)
{
	const auto frame = objectSprite.getLocalBounds();
	if (frame.height <= 0) return;
	const float scale = static_cast<float>(height) / frame.height;
	objectSprite.setScale(facingRight ? scale : -scale, scale);
	objectSprite.setOrigin(frame.width / 2.f, frame.height);
	objectSprite.setPosition(x + width / 2.f - camX, static_cast<float>(y + height - camY));

	if (objectSprite.getGlobalBounds().intersects({0, 0, SCREEN_W, SCREEN_H}))
		Renderer::window->draw(objectSprite);
}

Pow::Pow()
{
	type = 299;
	setSize(38, 60);
	objectTexture.loadFromFile("Sprites/4x upscaled/prisoner.png");
	objectSprite.setTexture(objectTexture);
	objectSprite.setTextureRect({0, 0, 119, 110});
	runTexture.loadFromFile("Sprites/4x upscaled/freePrisoner.png");
}

void Pow::release()
{
	freed = true;
	animationTime = 0;
	frameIndex = 0;
	facingRight = false; // The running sheet faces left.
}

void Pow::render(int camX, int camY)
{
	// Reconstruct the pose from the saved state, including when rewinding a rescue.
	objectSprite.setTexture(freed ? runTexture : objectTexture);
	objectSprite.setTextureRect(freed ? PrisonerRunFrames[frameIndex] : sf::IntRect(0,0,119,110));
	InteractableObject::render(camX,camY);
	if (freed && animationTime < 1.4f) {
		sf::Text thanks("THANKS!",Renderer::font,11);
		thanks.setPosition(float(x-camX-20),float(y-camY-20));
		thanks.setFillColor({255,221,128});
		thanks.setOutlineThickness(2);
		thanks.setOutlineColor({17,25,31});
		Renderer::window->draw(thanks);
	}
}

void Pow::update(float dt)
{
	applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	if (freed) velocityX = 200.f;
	moveWithTerrain(dt, freed);

	if (!freed) return;
	// Use elapsed escape time so prisoners also run away on long or signed maps.
	animationTime += dt;
	if (animationTime >= 2.f)
	{
		setActive(false);
		return;
	}
	if (velocityX != 0 && isOnGround())
		frameIndex = std::size_t(animationTime / .09f) % PrisonerRunFrames.size();
}

Supply::Supply(int spawnX, int spawnY) : Supply(spawnX, spawnY, std::rand() % 500) {}

Supply::Supply(int spawnX, int spawnY, int roll)
{
	type = 300;
	setSize(46, 40);
	setPos(spawnX, spawnY);
	objectTexture.loadFromFile("Sprites/4x upscaled/supply.png");
	objectSprite.setTexture(objectTexture);
	objectSprite.setTextureRect({0, 0, 130, 113});

	if (roll < 150) firearm = new HeavyMachineGun();
	else if (roll < 300) firearm = new RocketLauncher();
	else if (roll < 450) firearm = new FlameShot();
	else firearm = new LaserGun();
}

Supply::~Supply()
{
	delete firearm;
}

Firearm* Supply::getFireArm()
{
	return std::exchange(firearm, nullptr);
}

void Supply::update(float dt)
{
	applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	moveWithTerrain(dt);
}
