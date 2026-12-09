#include "Enemy.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>

Enemy::Enemy(int kind, int initialHealth, float speed, float interval, const char* walk,
	std::initializer_list<FrameColumns> frames)
	: moveSpeed(speed), frameDuration(interval)
{
	type = kind;
	setSize(32, 80);
	setHealth(initialHealth);
	walkTexture.loadFromFile(walk);
	const int frameHeight = static_cast<int>(walkTexture.getSize().y);
	for (const auto& columns : frames)
		walkFrames.emplace_back(columns.first, 0, columns.last - columns.first + 1, frameHeight);
	setBodyFrame(walkTexture, walkFrames.front());
}

void Enemy::moveTowardPlayer(int playerX)
{
	targetX = playerX;
	if (targetX != x) facingRight = targetX > x;
	velocityX = facingRight ? moveSpeed : -moveSpeed;
}

void Enemy::setBodyFrame(const sf::Texture& texture, sf::IntRect frame)
{
	bodySprite.setTexture(texture);
	bodySprite.setTextureRect(frame);
	const float scale = frame.height > 0 ? float(height) / frame.height : 1.f;
	bodySprite.setScale(facingRight ? -scale : scale, scale);
	bodySprite.setOrigin(frame.width / 2.f, static_cast<float>(frame.height));
}

void Enemy::moveBody(float dt)
{
	applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	moveWithTerrain(dt, true);
}

void Enemy::animateWalk(float dt)
{
	if (velocityX != 0 && isOnGround())
	{
		animationTime += dt;
		if (animationTime >= frameDuration)
		{
			animationTime -= frameDuration;
			frameIndex = (frameIndex + 1) % walkFrames.size();
		}
	}
	setBodyFrame(walkTexture, walkFrames[frameIndex]);
}

void Enemy::render(int camX, int camY)
{
	bodySprite.setPosition(x + width / 2.f - camX, static_cast<float>(y + height - camY));
	const sf::FloatRect screen(0.f, 0.f, SCREEN_W, SCREEN_H);
	if (bodySprite.getGlobalBounds().intersects(screen))
		Renderer::window->draw(bodySprite);
}

void Undead::update(float dt)
{
	moveBody(dt);
	animateWalk(dt);
}

Shooter::Shooter(int kind, int initialHealth, const char* walk,
	std::initializer_list<FrameColumns> frames, const char* fire, const char* bullet)
	: Enemy(kind, initialHealth, 90.f, 0.06f, walk, frames)
{
	fireTexture.loadFromFile(fire);
	bulletTexture.loadFromFile(bullet);
	bulletSprite.setTexture(bulletTexture);
	bulletSprite.setOrigin(0.f, getBulletHeight() / 2.f);
}

int Shooter::getBulletWidth() const { return static_cast<int>(bulletTexture.getSize().x); }
int Shooter::getBulletHeight() const { return static_cast<int>(bulletTexture.getSize().y); }

void Shooter::update(float dt)
{
	const bool inRange = std::abs(targetX - x) < 500;
	if (inRange || bulletShow) velocityX = 0;
	moveBody(dt);

	if (!bulletShow && inRange)
	{
		bulletShow = true;
		bulletDirection = facingRight;
		bulletX = static_cast<float>(bulletDirection ? x + width : x - 1);
		bulletY = y + height / 2.f;
	}
	if (bulletShow)
	{
		const auto size = fireTexture.getSize();
		setBodyFrame(fireTexture, {0, 0, static_cast<int>(size.x), static_cast<int>(size.y)});
		bulletShow = advanceShot(bulletX, bulletY, bulletDirection ? 1200.f : -1200.f, dt, SCREEN_W);
	}
	else
		animateWalk(dt);
}

void Shooter::render(int camX, int camY)
{
	Enemy::render(camX, camY);
	if (bulletShow)
	{
		bulletSprite.setPosition(bulletX - camX, bulletY - camY);
		bulletSprite.setScale(bulletDirection ? 1.f : -1.f, 1.f);
		Renderer::window->draw(bulletSprite);
	}
}

Mummy::Mummy()
	: Undead(30, 10000, 70.f, 0.06f, "Sprites/4x upscaled/mummy.png",
		{{49, 168}, {213, 332}, {365, 480}, {517, 632}, {721, 844}, {881, 1004},
			{1041, 1164}, {1197, 1328}, {1361, 1484}, {1517, 1640}, {1669, 1792},
			{1825, 1948}, {1973, 2100}, {2133, 2260}, {2313, 2436}, {2493, 2616},
			{2661, 2792}, {2829, 2972}, {3009, 3140}, {3161, 3284}, {3317, 3440}, {3473, 3596}})
{
}

Zombie::Zombie()
	: Undead(28, 10000, 90.f, 0.08f, "Sprites/4x upscaled/zombieWalking.png",
		{{12, 127}, {148, 263}, {280, 399}, {416, 535}, {552, 671}, {684, 807},
			{840, 943}, {972, 1079}, {1112, 1215}, {1252, 1351}, {1360, 1459},
			{1496, 1595}, {1632, 1755}, {1796, 1900}})
{
}

rebelSoldier::rebelSoldier()
	: Shooter(25, 2, "Sprites/4x upscaled/rebelSoldier.png",
		{{16, 150}, {164, 311}, {323, 491}, {512, 670}, {684, 831}, {844, 983},
			{996, 1131}, {1144, 1296}, {1307, 1467}, {1479, 1631}, {1643, 1792}, {1803, 1942}},
		"Sprites/4x upscaled/rebelFire.png", "Sprites/4x upscaled/bullet.png")
{
}

shieldedSoldier::shieldedSoldier()
	: Shooter(26, 5, "Sprites/4x upscaled/shieldSoldier.png",
		{{15, 130}, {143, 254}, {267, 386}, {399, 522}, {535, 658}, {671, 798},
			{811, 930}, {943, 1058}, {1071, 1182}, {1195, 1306}, {1319, 1426}, {1439, 1546}},
		"Sprites/4x upscaled/shieldedFire.png", "Sprites/4x upscaled/bullet.png")
{
}

bazookaSoldier::bazookaSoldier()
	: Shooter(27, 2, "Sprites/4x upscaled/bazookaSoldier.png",
		{{15, 178}, {191, 354}, {367, 526}, {539, 702}, {715, 874}, {887, 1050},
			{1063, 1226}, {1239, 1390}, {1403, 1550}, {1563, 1706}, {1719, 1866}},
		"Sprites/4x upscaled/bazookaFire.png", "Sprites/4x upscaled/specialBullet.png")
{
}

Martian::Martian()
	: Shooter(29, 5, "Sprites/4x upscaled/martian.png",
		{{26, 221}, {242, 441}, {462, 661}, {682, 885}, {906, 1113}, {1134, 1337},
			{1358, 1561}, {1582, 1789}, {1810, 2017}, {2038, 2245}, {2266, 2473},
			{2494, 2693}, {2718, 2909}, {2930, 3121}, {3142, 3333}, {3354, 3545}},
		"Sprites/4x upscaled/martianFire.png", "Sprites/4x upscaled/specialBullet.png")
{
}
