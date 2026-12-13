#pragma once

#include "Entity.h"
#include <initializer_list>

class Vehicle : public DamagableEntity
{
    friend class MissionArchive;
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
    virtual bool hasAirTurret() const { return type == 61; }
    int missileSlot() const { return hasAirTurret() ? 0 : missileMode; }
    void aimFlyer(float dx, float dy);
    void rotateAim(float degrees);
    sf::Vector2f gunDirection() const;
    sf::Vector2f gunMuzzle() const;
    void applyPilotControls(int movement, int vertical, bool shoot, bool exit);
	virtual void handleInput(float dt = 1.f / 60.f) {}

protected:
	Vehicle(int kind, sf::Vector2i size, const char* body, const char* bullet,
		std::initializer_list<sf::IntRect> frames);

	void handlePilotInput(bool flying, float dt);
	void moveVehicle(float dt, bool gravity, bool step);
	void startShot();
	bool independentAim = false;
    float bearing = 0;
    float gunTimer = 0, ordnanceTimer = 0;
	public:
	int missiles[3]{3,3,3};
	int missileMode = 0;
	void launchMissile();
	void setAppearance(const char* path, sf::IntRect frame);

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
	const sf::Texture& bulletTexture;
	sf::Sprite vehicleSprite, bulletSprite;
	std::vector<sf::IntRect> frames;
};

class GroundVehicle : public Vehicle
{
public:
	bool isGrounded() const { return isOnGround(); }
	void handleInput(float dt = 1.f / 60.f) override { handlePilotInput(false, dt); }
	void update(float dt) override { moveVehicle(dt, true, true); }

protected:
	using Vehicle::Vehicle;
};

class AerialVehicle : public Vehicle
{
public:
	void handleInput(float dt = 1.f / 60.f) override { handlePilotInput(true, dt); }
	void update(float dt) override { moveVehicle(dt, getOccupier() == nullptr, false); }

protected:
	using Vehicle::Vehicle;
};

class EnemyVehicle : public Vehicle
{
    friend class MissionArchive;
public:
    int tactic = -1;
    bool braced = false;
	bool isEnemy() const override { return true; }
	void moveTowardPlayer(int playerX) override;
	void update(float dt) override;
	void attackAt(Entity& target, float dt) override;

protected:
	using Vehicle::Vehicle;

private:
	int targetX = 0;
	bool hasTarget = false;
};

class MetalSlug : public GroundVehicle { public: MetalSlug(); };
class slugFlyer : public AerialVehicle { public: slugFlyer(); };
class Bradley : public EnemyVehicle { public: Bradley(); };
class Iron : public EnemyVehicle { public: Iron(); bool isBoss() const override { return true; } };
class Mariner : public AerialVehicle { public: Mariner(); void update(float dt) override; };
class Amphibious : public Mariner {
    int lastForm = -1;
    int currentForm() const;
public:
    Amphibious() { type = 63; }
    bool hasAirTurret() const override { return currentForm() == 1; }
    void update(float dt) override;
};
class FlyingTara : public EnemyVehicle { public: FlyingTara(); };
class EnemySub : public EnemyVehicle { public: EnemySub(); };
class Hairbuster : public FlyingTara { public: Hairbuster(){type=81; setHealth(30); setSize(175,85);} bool isBoss() const override{return true;} };
class SeaSatan : public EnemySub { public: SeaSatan(){type=82; setHealth(30);setSize(195,90);} bool isBoss() const override{return true;} };
