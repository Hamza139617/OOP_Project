#pragma once

#include "Entity.h"
#include <array>

class Soldier : public DamagableEntity
{
public:
	virtual void handleInput() = 0;
};

class PlayerSoldier : public Soldier
{
protected:
	using RunFrames = std::array<sf::IntRect, 6>;
	using KnifeFrames = std::array<sf::IntRect, 5>;

	PlayerSoldier(int character, int bodyHeight, int initialHealth, const char* body,
		const char* legs, const char* run, const char* fire, const char* knife,
		const char* machineGun, RunFrames runFrames, KnifeFrames knifeFrames);

	sf::Texture jumpTexture;

public:
	~PlayerSoldier() override;
	void handleInput() override;
	void update(float dt) override;
	void render(int camX, int camY) override;

	void finishVehicleExit();
	void applyControls(int movement, bool jump, bool shoot, bool melee, bool enter);
	void addWeapon(Firearm* newWeapon) override;
	void nextWeapon();
	int getAmmo() const;

	bool& getInVehicle() override { return enterRequested; }
	PlayerSoldier* getPlayerSoldier() override { return this; }
	bool isPlayer() const override { return true; }
	bool getFace() const override { return facingRight; }
	int& getHealth() override { return health; }
	bool getMeleeAttack() const override { return knifeTime >= 0; }
	bool& getShowBullet() override { return bulletShow; }
	int getBulletWidth() const override;
	int getBulletHeight() const override;
	int getBulletX() const override { return static_cast<int>(bulletX); }
	int getBulletY() const override { return static_cast<int>(bulletY); }

private:
	void updateAnimation(float dt);

	sf::Texture idleTexture, legsTexture, runTexture, fireTexture, knifeTexture, machineGunTexture, bulletTexture;
	sf::Sprite bodySprite, legSprite, bulletSprite;
	RunFrames runFrames;
	KnifeFrames knifeFrames;
	std::array<Firearm*, 5> weapons{};
	int weaponCount = 0;
	int currentWeapon = -1;
	bool heavyGun = false;
	bool enterRequested = false;
	bool jumpWasDown = false;
	bool enterWasDown = false;
	bool shotWasDown = false;
	bool knifeWasDown = false;
	bool bulletShow = false;
	bool bulletDirection = true;
	float bulletX = 0;
	float bulletY = 0;
	float fireTime = 0;
	float knifeTime = -1;
	float runTime = 0;
	int runFrame = 0;
};

class Marco : public PlayerSoldier { public: Marco(); };
class Tarma : public PlayerSoldier { public: Tarma(); };
class Eri : public PlayerSoldier { public: Eri(); };
class Fiolina : public PlayerSoldier { public: Fiolina(); };
