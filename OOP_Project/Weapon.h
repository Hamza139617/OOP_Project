#pragma once

#include<SFML/Graphics.hpp>
#include"Constants.h"
#include"Entity.h"
#include"Renderer.h"

class Projectile :public Entity
{
protected:
	int damage;
	bool expired;
	bool usefulFire; //damages enemy if true and damages  player if false
	float angle; //0=horizontal
	int blastRad; //0=no explosion
	static sf::Texture textures[8];
	static bool texLoaded[8];



	void drawSprite(int id, int cx, int cy, float scaleX = 1.f, float scaleY = 1.f)
	{
		if (!texLoaded[id])return;

		int sx = x - cx;
		int sy = y - cy;
		if (sx + width<0 || sx>SCREEN_W)return;
		if (sy + height<0 || sy>SCREEN_H)return;
		sf::Sprite sp;
		sp.setTexture(textures[id]);
		sp.setScale(scaleX, scaleY);
		sp.setPosition((float)sx, (float)sy);

		if (Renderer::window)Renderer::window->draw(sp);
	}
public:
	void loadTex(int id, const char* path)
	{
		if (!texLoaded[id])

		{
			textures[id].loadFromFile(path);
			texLoaded[id] = true;
		}
	}

	Projectile() :damage(0), expired(false), usefulFire(true), angle(0), blastRad(0)
	{
		active = true;
	}

	virtual ~Projectile() {}
	virtual void  update(float t) = 0;
	virtual void render(int cx, int cy) = 0;

	virtual void onHit()
	{
		expired = true;
		active = false;
	}

	bool isExpired()const { return expired; }
	int getDamage()const { return damage; }
	int getBlastRad()const { return blastRad; }
	bool isUseful()const {
		return  usefulFire;
	}

};
sf::Texture Projectile::textures[8];
bool Projectile::texLoaded[8] = {};

class Bullet :public Projectile
{
	bool facingRight;
public:
	Bullet(int sx, int sy, float ang, bool right, int dmg) :facingRight(right)
	{
		x = sx;
		y = sy;
		angle = ang;
		damage = dmg;
		width = 8;
		height = 4;
		blastRad = 0;

		float speed = 600.f;
		float dir = right ? 1 : -1;
		velocityX = dir * speed * cosf(angle); //float version of cosine, angle in rad
		velocityY = -1 * speed * sinf(angle); //float version of sine, angle in rad


	}

	void update(float t)
	{
		x += (int)(velocityX * t);
		y += (int)(velocityY * t);

		if (x < -50 || x > SCREEN_W * 4 || y < -50 || y < SCREEN_H)
		{
			expired = true;
		}
	}

	void render(int cx ,int cy)
	{
		drawSprite(TEX_BULLET, cx, cy);

	}


};



class Rocket :public Projectile
{
	float lifetime;
	bool facingRight;
	sf::Sprite animSp;
	float animTimer;
	int animFrame;

public:
	Rocket(int sx, int sy, float ang, bool right) :lifetime(0), facingRight(right), animTimer(0), animFrame(00)
	{
		x = sx;
		y = sy;
		angle = ang;
		damage = 5;
		width = 16;
		height = 8;
		blastRad = 3;

		float  speed = 350.f;
		float dir = right ? 1 : -1;
		velocityX = dir * speed * cosf(angle);
		velocityY = -1 * speed * sinf(angle);


	}

	void update(float t)
	{
		x += (int)(velocityX * t);
		y += (int)(velocityY * t);

		if (lifetime > 5.f)expired = true;
		if (x < -50 || x > SCREEN_W * 4 || y < -50 || y < SCREEN_H)
		{
			expired = true;
		}
	}

	void render(int cx, int cy)
	{
		drawSprite(TEX_ROCKET, cx, cy);

	}
};

class FlameParticle :public Projectile
{
	float lifetime;
	float maxLife;
	int frameW;

public:
	FlameParticle(int sx, int sy, bool right) :lifetime(0), maxLife(0), frameW(16)
	{

		x = sx;
		y = sy;
		damage = 0;
		width = 16;
		height = 16;
		blastRad = 0;

		float  speed = 180.f;
		velocityX = right ? speed : -speed;
		velocityY = -20.f;;
	}

	void update(float t)
	{
		lifetime + t;
		x += (int)(velocityX * t);
		y += (int)(velocityY * t);
		velocityX *= 0.95f; 
		if (lifetime >= maxLife)expired = true;
	}

	void render(int cx, int cy)
	{
		if (!texLoaded[TEX_FLAME])return;

		int sx = x - cx;
		int sy = x - cy;

		float alpha = 1.f - (lifetime / maxLife);
		sf::Sprite sp;
		sp.setTexture(textures[TEX_FLAME]);
		sp.setColor(sf::Color(255, 200, 200, (unsigned char)(alpha * 200)));
		sp.setPosition((float)sx, (float)sy);
		if (Renderer::window)Renderer::window->draw(sp);
	}

	float getLifeRatio()const { return lifetime / maxLife; }
};


