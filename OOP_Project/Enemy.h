#pragma once

#include "Entity.h"
#include <initializer_list>

class Enemy : public DamagableEntity
{
    friend class MissionArchive;
public:
	bool isEnemy() const override { return true; }
	int& getHealth() override { return health; }
	void moveTowardPlayer(int playerX) override;
	void render(int camX, int camY) override;
	void attackAt(Entity& target, float dt) override;

protected:
	struct FrameColumns { int first, last; };
	Enemy(int kind, int initialHealth, float speed, float frameDuration, const char* walk,
		std::initializer_list<FrameColumns> frames);

	void moveBody(float dt);
	void animateWalk(float dt);
	void setBodyFrame(const sf::Texture& texture, sf::IntRect frame);
	float firePose = 0;
	int targetX = 0;

private:
	float moveSpeed;
	float frameDuration;
	float animationTime = 0;
	std::size_t frameIndex = 0;
	const sf::Texture* walkTexture;
	sf::Sprite bodySprite;
	std::vector<sf::IntRect> walkFrames;
};

class Undead : public Enemy
{
public:
	void update(float dt) override;

protected:
	using Enemy::Enemy;
};

class Shooter : public Enemy
{
public:
	void update(float dt) override;
	void render(int camX, int camY) override;
	bool& getShowBullet() override { return bulletShow; }
	int getBulletX() const override { return static_cast<int>(bulletX); }
	int getBulletY() const override { return static_cast<int>(bulletY); }
	int getBulletWidth() const override;
	int getBulletHeight() const override;

protected:
	Shooter(int kind, int initialHealth, const char* walk, std::initializer_list<FrameColumns> frames,
		const char* fire, const char* bullet);

private:
	const sf::Texture *fireTexture, *bulletTexture;
	sf::Sprite bulletSprite;
	bool bulletShow = false;
	bool bulletDirection = false;
	float bulletX = 0;
	float bulletY = 0;
};

class Mummy : public Undead {
public:
    Mummy();
    static void drawRemains(float centerX, float feet, bool facingRight, bool destroyed, float progress);
};
class Zombie : public Undead { public: Zombie(); };
class rebelSoldier : public Shooter { public: rebelSoldier(); };
class shieldedSoldier : public Shooter {
    friend class MissionArchive;
    float guardTime = 0, guardDuration = 0, reloadDuration = 0;
    void showShieldPose();
    bool exposedFacingRight = false;
public:
    shieldedSoldier();
    // Returns true while the soldier turns away to reload.
    bool reloadShield(const Entity& target, float dt, std::minstd_rand& random);
    void update(float dt) override;
};
class bazookaSoldier : public Shooter { public: bazookaSoldier(); };
class Grenadier : public rebelSoldier {
public:
    Grenadier() { type = 31; }
    void update(float dt) override;
};
class Martian : public Shooter { public: Martian(); };

class FactoryRobot : public DamagableEntity
{
    friend class MissionArchive;
    bool flying() const { return type == 33; }
    float animation = 0, firing = 0, hurt = 0;
    int targetX = 0, targetY = 0, lastHP = 0;
public:
    explicit FactoryRobot(bool drone);
    void trackAltitude(int targetTop) { targetY = targetTop; }
    bool isEnemy() const override { return true; }
    int& getHealth() override { return health; }
    void moveTowardPlayer(int tx) override { targetX = tx; }
    void attackAt(Entity& target, float dt) override;
    void update(float dt) override;
    void render(int camX, int camY) override;
    static void drawFrame(int kind, int row, int frame, float cx, float bottom, bool right);
};
