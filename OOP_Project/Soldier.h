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
    friend class MissionArchive;
protected:
	using RunFrames = std::array<sf::IntRect, 6>;
	using KnifeFrames = std::array<sf::IntRect, 5>;

	PlayerSoldier(int character, int bodyHeight, int initialHealth, const char* body,
		const char* legs, const char* run, const char* fire, const char* knife,
		const char* machineGun, RunFrames runFrames, KnifeFrames knifeFrames);

	const sf::Texture* jumpTexture=nullptr;

public:
	~PlayerSoldier() override;
	void handleInput() override;
	void handleInput(bool shoot);
	void update(float dt) override;
	void render(int camX, int camY) override;

	void finishVehicleExit();
    void advanceCombatTimers(float dt);
	void applyControls(int movement, bool jump, bool shoot, bool melee, bool enter);
	void addWeapon(Firearm* newWeapon) override;
	void nextWeapon();
	int getAmmo() const;
    int lives = 2;
    int grenades = 10, fireBombs = 0;
    bool fireBombSelected=false;
    int saturation = 0;
    bool invincible = false;
    float immunity = 0, power = 0, transformTime = 0, aim = 0;
    int form = 0;
    float cooldown = 0, knifeCooldown = 0, grenadeCooldown = 0;
    bool wantsSupplies = false, keepWeapon = false;
    int weaponKind() const;
    void equipKind(int kind);
    bool triggerHeld=false;
    void usePower();
    void throwGrenade();
    bool launchGrenadeFrom(Entity& source);
    bool usesFireBomb() const { return type == 2 || fireBombSelected; }
    int selectedGrenades() const { return type != 2 && fireBombSelected ? fireBombs : grenades; }
    void supply(int amount, bool replace, Firearm* weapon, bool fireBomb=false);
    void transform(int enemyKind);
    void aimStep(float delta);
    void extraControls(bool grenade, bool powerKey, bool cycle, bool accept, bool keep);
    bool penetratingKnife() const { return type == 0; }
    void grantArsenal();
    sf::Color actorTint=sf::Color::White;
    void presentAt(Entity& actor,float dt,sf::Color tint);
    void setCrouched(bool down);
    int reserveAmmo = 0;
    int& ammoField();
    bool takeDamage(int damage) override;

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
	int standingHeight = 86;
	void updateAnimation(float dt);

	const sf::Texture &idleTexture, &legsTexture, &runTexture, &fireTexture, &knifeTexture, &machineGunTexture, &bulletTexture;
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
	bool flameCharged = false;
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
