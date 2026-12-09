#pragma once

#include "Entity.h"
#include <initializer_list>

class Vehicle : public DamagableEntity
{
public:
	bool isVehicle() const override { return true; }
	int& getHealth() override { return health; }
	bool getFace() const override { return facingRight; }
	bool& getShowBullet() override { return bulletShow; }
	int getBulletX() const override { return static_cast<int>(bulletX); }
	int getBulletY() const override { return static_cast<int>(bulletY); }
	int getBulletWidth() const override;
	int getBulletHeight() const override;
	void render(int camX, int camY) override;

	PlayerSoldier* getOccupier() const { return occupier; }
	bool tryEnter(PlayerSoldier& player);
	void exitVehicle();
	void applyPilotControls(int movement, int vertical, bool shoot, bool exit);
	virtual void handleInput() {}

protected:
	Vehicle(int kind, sf::Vector2i size, const char* body, const char* bullet,
		std::initializer_list<sf::IntRect> frames);

	void handlePilotInput(bool flying);
	void moveVehicle(float dt, bool gravity, bool step);
	void startShot();

private:
	PlayerSoldier* occupier = nullptr;
	bool enterWasDown = false;
	bool shotWasDown = false;
	bool bulletShow = false;
	bool bulletDirection = true;
	float bulletX = 0;
	float bulletY = 0;
	float bulletScale = 1;
	float frameTime = 0;
	std::size_t frameIndex = 0;
	sf::Texture vehicleTexture, bulletTexture;
	sf::Sprite vehicleSprite, bulletSprite;
	std::vector<sf::IntRect> frames;
};

class GroundVehicle : public Vehicle
{
public:
	bool isGrounded() const { return isOnGround(); }
	void handleInput() override { handlePilotInput(false); }
	void update(float dt) override { moveVehicle(dt, true, true); }

protected:
	using Vehicle::Vehicle;
};

class AerialVehicle : public Vehicle
{
public:
	void handleInput() override { handlePilotInput(true); }
	void update(float dt) override { moveVehicle(dt, getOccupier() == nullptr, false); }

protected:
	using Vehicle::Vehicle;
};

class EnemyVehicle : public Vehicle
{
public:
	bool isEnemy() const override { return true; }
	void moveTowardPlayer(int playerX) override;
	void update(float dt) override;

protected:
	using Vehicle::Vehicle;

private:
	int targetX = 0;
	bool hasTarget = false;
};

class MetalSlug : public GroundVehicle { public: MetalSlug(); };
class slugFlyer : public AerialVehicle { public: slugFlyer(); };
class Bradley : public EnemyVehicle { public: Bradley(); };
class Iron : public EnemyVehicle { public: Iron(); };
