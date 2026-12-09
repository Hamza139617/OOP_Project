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

void Pow::update(float dt)
{
	applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	if (freed) velocityX = 200.f;
	moveWithTerrain(dt, freed);

	if (!freed) return;
	if (x >= 2000)
	{
		setActive(false);
		return;
	}
	if (velocityX != 0 && isOnGround())
	{
		constexpr float frameDuration = 0.09f;
		animationTime += dt;
		if (animationTime >= frameDuration)
		{
			animationTime -= frameDuration;
			frameIndex = (frameIndex + 1) % PrisonerRunFrames.size();
		}
	}
	objectSprite.setTexture(runTexture);
	objectSprite.setTextureRect(PrisonerRunFrames[frameIndex]);
	facingRight = false; // The running sheet faces left.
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

	if (roll <= 100) firearm = new HeavyMachineGun();
	else if (roll <= 200 || roll > 400) firearm = new RocketLauncher();
	else if (roll <= 300) firearm = new FlameShot();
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
