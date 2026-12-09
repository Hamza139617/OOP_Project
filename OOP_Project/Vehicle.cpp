#include "Vehicle.h"
#include "Renderer.h"
#include "Soldier.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float PilotSpeed = 180.f;
constexpr float EnemySpeed = 60.f;
constexpr float ShotSpeed = 1200.f;
constexpr float FrameDuration = 0.08f;
}

Vehicle::Vehicle(int kind, sf::Vector2i size, const char* body, const char* bullet,
	std::initializer_list<sf::IntRect> frameRects)
	: frames(frameRects)
{
	type = kind;
	setSize(size.x, size.y);
	vehicleTexture.loadFromFile(body);
	vehicleSprite.setTexture(vehicleTexture);

	bulletTexture.loadFromFile(bullet);
	bulletSprite.setTexture(bulletTexture);
	const auto bulletSize = bulletTexture.getSize();
	bulletScale = bulletSize.x > 64 ? 0.45f : 1.f;
	bulletSprite.setOrigin(0.f, bulletSize.y / 2.f);
}

int Vehicle::getBulletWidth() const { return static_cast<int>(bulletTexture.getSize().x * bulletScale); }
int Vehicle::getBulletHeight() const { return static_cast<int>(bulletTexture.getSize().y * bulletScale); }

bool Vehicle::tryEnter(PlayerSoldier& player)
{
	if (occupier) return false;
	occupier = &player;
	enterWasDown = true;
	player.setActive(false);
	return true;
}

void Vehicle::exitVehicle()
{
	if (!occupier) return;
	const int exitX = x + (width - occupier->getW()) / 2;
	const int exitY = std::max(0, y + height - occupier->getH());
	if (const Level* level = getCollisionLevel())
	{
		if (!occupier->tryPlace(*level, exitX, exitY))
			occupier->placeOnTerrain(*level, exitX);
	}
	else
		occupier->setPos(exitX, exitY);

	occupier->setVel(0, 0);
	occupier->finishVehicleExit();
	occupier = nullptr;
	setVel(0, 0);
}

void Vehicle::handlePilotInput(bool flying)
{
	const bool enter = sf::Keyboard::isKeyPressed(sf::Keyboard::E);
	const bool shot = sf::Keyboard::isKeyPressed(sf::Keyboard::X);
	const int movement = int(sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
		- int(sf::Keyboard::isKeyPressed(sf::Keyboard::Left));
	const int vertical = flying ? int(sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
		- int(sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) : 0;
	applyPilotControls(movement, vertical, shot && !shotWasDown, enter && !enterWasDown);
	enterWasDown = enter;
	shotWasDown = shot;
}

void Vehicle::applyPilotControls(int movement, int vertical, bool shoot, bool exit)
{
	if (!occupier) return;
	if (exit) { exitVehicle(); return; }
	velocityX = std::clamp(movement, -1, 1) * PilotSpeed;
	if (velocityX != 0) facingRight = velocityX > 0;
	if (type == 61) velocityY = std::clamp(vertical, -1, 1) * PilotSpeed;
	if (shoot) startShot();
}

void Vehicle::startShot()
{
	if (bulletShow) return;
	bulletShow = true;
	bulletDirection = facingRight;
	bulletX = static_cast<float>(bulletDirection ? x + width : x - 1);
	bulletY = y + height / 2.f;
}

void Vehicle::moveVehicle(float dt, bool gravity, bool step)
{
	if (gravity) applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	moveWithTerrain(dt, step);

	if (velocityX != 0 && isOnGround())
	{
		frameTime += dt;
		if (frameTime >= FrameDuration)
		{
			frameTime -= FrameDuration;
			frameIndex = (frameIndex + 1) % frames.size();
		}
	}
	else
	{
		frameTime = 0;
		frameIndex = 0;
	}
	if (bulletShow)
		bulletShow = advanceShot(bulletX, bulletY, bulletDirection ? ShotSpeed : -ShotSpeed, dt, SCREEN_W);
}

void Vehicle::render(int camX, int camY)
{
	const auto frame = frames[frameIndex];
	vehicleSprite.setTextureRect(frame);
	vehicleSprite.setScale((facingRight ? 1.f : -1.f) * width / frame.width,
		static_cast<float>(height) / frame.height);
	vehicleSprite.setOrigin(frame.width / 2.f, static_cast<float>(frame.height));
	vehicleSprite.setPosition(x + width / 2.f - camX, static_cast<float>(y + height - camY));
	if (vehicleSprite.getGlobalBounds().intersects({0, 0, SCREEN_W, SCREEN_H}))
		Renderer::window->draw(vehicleSprite);

	if (bulletShow)
	{
		bulletSprite.setScale(bulletDirection ? bulletScale : -bulletScale, bulletScale);
		bulletSprite.setPosition(bulletX - camX, bulletY - camY);
		Renderer::window->draw(bulletSprite);
	}
}

void EnemyVehicle::moveTowardPlayer(int playerX)
{
	targetX = playerX;
	hasTarget = true;
}

void EnemyVehicle::update(float dt)
{
	if (hasTarget)
	{
		facingRight = targetX > x;
		if (std::abs(targetX - x) < 500)
		{
			velocityX = 0;
			startShot();
		}
		else
			velocityX = facingRight ? EnemySpeed : -EnemySpeed;
	}
	moveVehicle(dt, true, true);
}

MetalSlug::MetalSlug()
	: GroundVehicle(60, {140, 112}, "Sprites/metal_slug_forward.png", "Sprites/metalSlugBullet.png",
		{{0, 0, 58, 55}, {63, 0, 59, 55}, {127, 0, 59, 55}, {191, 0, 60, 55}})
{
}

slugFlyer::slugFlyer()
	: AerialVehicle(61, {132, 78}, "Sprites/slug_flyer_idle.png",
		"Sprites/4x upscaled/flyingTaraMissile.png", {{0, 0, 79, 47}})
{
}

Bradley::Bradley()
	: EnemyVehicle(70, {142, 95}, "Sprites/4x upscaled/bradleyMoving.png",
		"Sprites/4x upscaled/flyingTaraMissile.png",
		{{22, 0, 316, 218}, {346, 0, 316, 218}, {670, 0, 316, 218}, {994, 0, 316, 218}})
{
	setHealth(30);
}

Iron::Iron()
	: EnemyVehicle(70, {180, 114}, "Sprites/4x upscaled/ironMoving.png",
		"Sprites/4x upscaled/flyingTaraMissile.png",
		{{4, 0, 176, 114}, {185, 0, 175, 114}, {365, 0, 176, 114}, {546, 0, 175, 114}})
{
	setHealth(30);
}
