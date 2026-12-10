#include "Enemy.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include "GameTextures.h"

Enemy::Enemy(int kind, int initialHealth, float speed, float interval, const char* walk,
	std::initializer_list<FrameColumns> frames)
	: moveSpeed(speed), frameDuration(interval)
{
	type = kind;
	setSize(32, 80);
	setHealth(initialHealth);
	walkTexture = &gameTexture(walk);
	const int frameHeight = static_cast<int>(walkTexture->getSize().y);
	for (const auto& columns : frames)
		walkFrames.emplace_back(columns.first, 0, columns.last - columns.first + 1, frameHeight);
	setBodyFrame(*walkTexture, walkFrames.front());
}

void Enemy::moveTowardPlayer(int playerX)
{
	targetX = playerX;
	if (targetX != x) facingRight = targetX > x;
	velocityX = neuralControl ? intent[neat::Move]*moveSpeed : (facingRight ? moveSpeed : -moveSpeed)*pace;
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
	float approach=velocityX;
    moveWithTerrain(dt, true);
    if(grudge && approach!=0 && velocityX==0 && isOnGround())velocityY=JUMP_FORCE;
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
	setBodyFrame(*walkTexture, walkFrames[frameIndex]);
}

void Enemy::render(int camX, int camY)
{
	bodySprite.setPosition(x + width / 2.f - camX, static_cast<float>(y + height - camY));
	const sf::FloatRect screen(0.f, 0.f, SCREEN_W, SCREEN_H);
	if (!bodySprite.getGlobalBounds().intersects(screen))return;
    if(parachute){
        float xx=x+width*.5f-camX,yy=float(y-camY);
        sf::VertexArray silk(sf::TriangleFan);silk.append({{xx,yy-39},sf::Color(186,178,139)});
        sf::VertexArray cords(sf::Lines);
        for(int i=0;i<=12;++i){float a=float(PI)*i/12.f;
            float px=xx+42*std::cos(a),py=yy-36-25*std::sin(a);
            silk.append({{px,py},sf::Color(139,149,120)});
            if(i%4==0){cords.append({{px,py},sf::Color(174,172,144)});cords.append({{xx,yy+8},sf::Color(154,145,115)});}
        }
        Renderer::window->draw(silk);Renderer::window->draw(cords);
    }
    Renderer::window->draw(bodySprite);
    if(type==29 && !phaseTwo){
        sf::CircleShape pod(21,18);pod.setScale(1.5f,.34f);pod.setPosition(x-camX-14.f,y+height*.62f-camY);
        pod.setFillColor(sf::Color(110,144,149));pod.setOutlineThickness(3);pod.setOutlineColor({54,75,91});Renderer::window->draw(pod);
    }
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
	fireTexture = &gameTexture(fire);
	bulletTexture = &gameTexture(bullet);
	bulletSprite.setTexture(*bulletTexture);
	bulletSprite.setOrigin(0.f, getBulletHeight() / 2.f);
}

int Shooter::getBulletWidth() const { return static_cast<int>(bulletTexture->getSize().x); }
int Shooter::getBulletHeight() const { return static_cast<int>(bulletTexture->getSize().y); }

void Enemy::attackAt(Entity& target, float dt)
{
    if (parachute && !isOnGround()) return;
    if ((attackWait -= dt) > 0 || type == 30 || std::abs(targetX-x) > 540) return;
    if(!neuralControl)facingRight = targetX > x;
    const float dx = float(std::max(1,std::abs(targetX-x)));
    const float dy = y + height*.4f - target.getY() - target.getH()*.4f;
    const float aim = neuralControl ? intent[neat::Aim]*100.f : std::atan2(dy,dx) * float(180./PI);
    if (type == 29 && !phaseTwo) {
        if (dx > width + 18) return;
        emit(AttackKind::Beam,-90,900,4);
    } else if (type == 31 || type == 27) {
        emit(type == 31 ? AttackKind::Grenade : AttackKind::Rocket, type == 31 ? 48.f : 55.f,
             std::sqrt(GRAVITY * dx),5,48,4);
        if(type==27)outgoing.back().pulse=GRAVITY;
    } else emit(AttackKind::Bullet,aim,450.f,3);
    attackWait = grudge ? 0.85f : 1.8f;
}

void Shooter::update(float dt)
{
    if (type == 29 && !phaseTwo) {
        velocityY = std::clamp((100.f-y)*2.f,-110.f,110.f);
        moveWithTerrain(dt); animateWalk(dt); return;
    }
    if (parachute && !isOnGround()) {
        setVel(0,65); moveWithTerrain(dt); animateWalk(dt); return;
    }
    parachute = false;
    if (!neuralControl && std::abs(targetX-x) < 190 + std::abs(pursuitOffset)*2 && !grudge) velocityX = 0;
    moveBody(dt);
    if (attackWait > 1.55f) {
        auto size = fireTexture->getSize();
        setBodyFrame(*fireTexture,{0,0,int(size.x),int(size.y)});
    } else animateWalk(dt);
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
	: Undead(30, 5, 70.f, 0.06f, "Sprites/4x upscaled/mummy.png",
		{{49, 168}, {213, 332}, {365, 480}, {517, 632}, {721, 844}, {881, 1004},
			{1041, 1164}, {1197, 1328}, {1361, 1484}, {1517, 1640}, {1669, 1792},
			{1825, 1948}, {1973, 2100}, {2133, 2260}, {2313, 2436}, {2493, 2616},
			{2661, 2792}, {2829, 2972}, {3009, 3140}, {3161, 3284}, {3317, 3440}, {3473, 3596}})
{
}

Zombie::Zombie()
	: Undead(28, 5, 90.f, 0.08f, "Sprites/4x upscaled/zombieWalking.png",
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
	: Shooter(29, 3, "Sprites/4x upscaled/martian.png",
		{{26, 221}, {242, 441}, {462, 661}, {682, 885}, {906, 1113}, {1134, 1337},
			{1358, 1561}, {1582, 1789}, {1810, 2017}, {2038, 2245}, {2266, 2473},
			{2494, 2693}, {2718, 2909}, {2930, 3121}, {3142, 3333}, {3354, 3545}},
		"Sprites/4x upscaled/martianFire.png", "Sprites/4x upscaled/specialBullet.png")
{
}
