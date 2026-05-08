#include"Vehicle.h"
#include"Constants.h"
#include"Entity.h"
#include"Soldier.h"
#include"Renderer.h"
#include<cmath>

Vehicle::Vehicle() : type(-1), speed(120), movingRight(false), movingLeft(false), pilot(nullptr)
{
	width = 48;
	height = 32;
	setHealth(METAL_SLUG_HP);
	setActive(false);
}

GroundVehicle::GroundVehicle() :bulletSpeed(400.0f)
{
	type = METAL_SLUG;
}

AerialVehicle::AerialVehicle() :flyHeight(300.0f), missileCount(4)
{
	type = SLUG_FLYER;
}

AquaticVehicle::AquaticVehicle() :missileType(MISSILE_HORIZONTAL), missilePerType(3)
{
	type = SLUG_MARINER;
}

MetalSlug::MetalSlug() :fireTimer(0), fireRate(8.0f), angle(0), isFiring(false)
{
	type = METAL_SLUG;
	speed = 160;
	facingRight = true;
	width = 56;
	height = 36;
	setHealth(METAL_SLUG_HP);
}

void MetalSlug::enter(PlayerSoldier* p)
{
	pilot = p;
	active = true;
}

void MetalSlug::exit()
{
	pilot = nullptr;
	active = false;
}

void MetalSlug::move(float x)
{
	if (!active)return;
	if (movingRight)
	{
		this->x += (int)(speed * x);
		facingRight = true;
	}
	else if (movingLeft)
	{
		this->x -= (int)(speed * x);
		facingRight = false;
	}
	velocityY += GRAVITY * x;
	if (velocityY > MAX_FALL)velocityY = MAX_FALL;
	this->y += (int)(velocityY * x);
}

void MetalSlug::attack()
{
	isFiring = true;
}

void MetalSlug::update(float r)
{
	if (!active)return;
	if (pilot)
	{
		movingRight = pilot->getMovingRight();
		movingLeft = pilot->getMovingLeft();
		pilot->setPos(this->x + width / 2 - pilot->getW() / 2, y - pilot->getH() + 8);
	}

	move(r);
	updateDamageState(r);

	fireTimer += r;
	if (fireTimer >= 1.0f / fireRate)
	{
		fireTimer = 0.0f;
	}


}

void MetalSlug::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;

	if (sx + width<0 || sx>SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;

	sf::Sprite sp;
	sp.setTexture(Renderer::textures[TEX_METAL_SLUG]);
	int frameW = 56; int frameH = 36;
	//sp.setTextureRect(sf::IntRect(currentFrame * frameW, 0, frameW, frameH));
	sp.setPosition(sx, sy);
	if (!facingRight) {
		sp.setScale(-1, 1);
		sp.move(frameW, 0);
	}
	Renderer::window->draw(sp);
	Renderer::drawTile(TEX_METAL_SLUG, sx, sy);


}

SlugFlyer::SlugFlyer():fireTimer(0.0f), fireRate(4.0f), isFiring(false)
{
	type = SLUG_FLYER;
	speed = 180;
	facingRight = true;
	missileCount = 4;
	width = 60;
	height = 28;
	setHealth(SLUG_FLYER_HP);
}

void  SlugFlyer::enter(PlayerSoldier* p)
{
	pilot = p;
	active = true;
}

void SlugFlyer::exit()
{
	pilot = nullptr;
	active = false;
}

void SlugFlyer::move(float h)
{
	if (!active)return;;
	if (movingRight)
	{

		x += (int)(speed * h);
		facingRight = true;
	}
	else if (movingLeft)
	{

		x -= (int)(speed * h);
		facingRight = false;
	}

	if (pilot)
	{
		y += (int)(velocityY * h);

	}
	if (y < 0)
	{
		y = 0;
		velocityY = 0;
	}
}

void SlugFlyer::attack()
{
	isFiring = true;
}

void SlugFlyer::fireMissile()
{
	if (missileCount <= 0)return;
	missileCount--;
	//spawning in other file, entityManager
}

void SlugFlyer::update(float p)
{
	if (!active)return;
	if (pilot)
	{
		movingRight = pilot->getMovingRight();
		movingLeft = pilot->getMovingLeft();
		velocityY = pilot->getSpeedY();
		pilot->setPos(x + width / 2 - pilot->getW() / 2, y - pilot->getH() + 4);
	}
	move(p);
	updateDamageState(p);

	fireTimer += p;
	if (fireTimer >= 1.0f / fireRate)fireTimer = 1;

}

void SlugFlyer::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;
	if (sx + width<0 || sx>SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;

	Renderer::drawTile(TEX_SLUG_FLYER, sx, sy);
}

SlugMariner::SlugMariner() :isFiring(false), fireTimer(0.0f), fireRate(3.0f)
{
	type = SLUG_MARINER;
	speed = 200;
	missileType = MISSILE_HORIZONTAL;
	missilePerType = 3;
	width = 64;
	height = 32;
	setHealth(SLUG_MARINER_HP);

	ammoPerType[MISSILE_HORIZONTAL] = 3;
	ammoPerType[MISSILE_VERTICAL] = 3;
	ammoPerType[MISSILE_REVERSE] = 3;
}

void SlugMariner::enter(PlayerSoldier* p)
{
	pilot = p;
	active = true;
}

void SlugMariner::exit()
{
	pilot = nullptr;
	active = false;
}

void SlugMariner::move(float t)
{
	if (!active)return;
	if (movingRight)x += (int)(speed * t);
	else if (movingLeft)x -= (int)(speed * t);

	y += (int)(velocityY * t);

}

void SlugMariner::attack()
{
	fireMissile(missileType);
}

void SlugMariner::fireMissile(int type)
{
	if (type < 0 || type>2)return;
	if (ammoPerType[type] <= 0)return;
	ammoPerType[type]--;

	//spawning will be done in entitymanager
}

void SlugMariner::update(float t)
{
	if (!active)return;
	if (pilot)
	{
		movingRight = pilot->getMovingRight();
		movingLeft = pilot->getMovingLeft();
		velocityY = pilot->getSpeedY() * 0.5f;
		pilot->setPos(x + width / 2 - pilot->getW() / 2, y - pilot->getH() + 4);
	}
	move(t);
	updateDamageState(t);
	fireTimer += t;
	if (fireTimer >= 1.0f / fireRate)fireTimer = 0.0f;

}

int SlugMariner::getAmmo(int type)const
{
    if (type < 0 || type > 2) return 0;
	return ammoPerType[type];
}

void SlugMariner::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;
	if (sx + width < 0 || sx > SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;

	Renderer::drawTile(TEX_WATER, sx, sy);
	//TEX_WATER to be relpaced by slugmariner teture indx
}

AmbiguousSlug::AmbiguousSlug() :currentVehicle(nullptr), currentState(STATE_GROUND)
{
	type = AMBIGUOUS;
	width = 56;
	height = 36;
	ground = new MetalSlug();
	air = new SlugFlyer();
	water = new SlugMariner();
	currentVehicle = ground;
	setHealth(METAL_SLUG_HP);
}

AmbiguousSlug::~AmbiguousSlug()
{
	delete ground;
	delete  air;
	delete water;
}

void AmbiguousSlug::syncPilotToActive()
{
	if (ground)ground->enter(pilot);
	if (air)air->enter(pilot);
	if (water)water->enter(pilot);
}

void AmbiguousSlug::enter(PlayerSoldier* p)
{
	pilot = p;
	active = true;
	syncPilotToActive();
}

void AmbiguousSlug::exit()
{
	if (ground)ground->exit();
	if (air)air->exit();
	if (water)water->exit();
	pilot = nullptr;
	active = false;
}

void AmbiguousSlug::transitionToMetal()
{
	if (currentState == STATE_GROUND)return;
	currentState = STATE_GROUND;
	currentVehicle = ground;
	ground->setPos(x, y);
	ground->enter(pilot);
}

void AmbiguousSlug::transitionToFlyer()
{
	if (currentState == STATE_AIR)return;
	currentState = STATE_AIR;
	currentVehicle = air;
	air->setPos(x, y);
	air->enter(pilot);
}

void AmbiguousSlug::transitionToMariner()
{
	if (currentState == STATE_WATER)return;
	currentState = STATE_WATER;
	currentVehicle = water;
	water->enter(pilot);
	water->setPos(x, y);
}

void AmbiguousSlug::move(float t)
{
	if (currentVehicle)currentVehicle->move(t);
	x = currentVehicle ? currentVehicle->getX() : x;
	y = currentVehicle ? currentVehicle->getY() : y;
}

void AmbiguousSlug::attack()
{
	if (currentVehicle)currentVehicle->attack();
}

void AmbiguousSlug::update(float t)
{
	if (!active)return;
	if (currentVehicle)
	{
		currentVehicle->update(t);
		x = currentVehicle->getX();
		y = currentVehicle->getY();
	}
	updateDamageState(t);
}

void AmbiguousSlug::render(int cx, int cy)
{
	if (currentVehicle)currentVehicle->render(cx, cy);
}

EnemyVehicle::EnemyVehicle() :type(-1), speed(60), movingRight(false), movingLeft(false)
{
	width = 48;
	height = 32;
}

FlyingTara::FlyingTara() :flyHeight(200.0f), grenadeTimer(0.0f), grenadeInterval(3.0f), isAbovePlayer(false), targetX((0.0f))
{
	type = ENEMY_TARA;
	speed = 80;
	width = 48;
	height = 28;
	setHealth(5);
}

void FlyingTara::move(float t)
{
	float dx = targetX - (float)x;
	if (dx > 4.0f)
	{
		x += (int)(speed * t);
		movingLeft = false;
		movingRight = true;
	}
	else if (dx < -4.0f)
	{
		x -= (int)(speed * t);
		movingRight = true;
		movingLeft = false;
	}
	else
	{
		movingRight = movingLeft = false;
	}
	y = (int)flyHeight;
}

void FlyingTara::attack()
{
	if (isAbovePlayer); // drop a grenade
}

void FlyingTara::update(float t)
{
	if (!active)return;
	move(t);
	updateDamageState(t);
	
	grenadeTimer += t;
	if (grenadeTimer >= grenadeInterval)
	{
		grenadeTimer = 0;
		if (isAbovePlayer) attack();
	}
}

void FlyingTara::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;
	if (sx + width<0 || sx>SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;
	Renderer::drawTile(TEX_SOLID, sx, sy);
	//TEX_SOLID to be replaced by flying tara sprites
}

Bradley::Bradley() :range(600.0f), fireTimer(0.0f), fireInterval(4.0f), isStationary(true)
{
	type = ENEMY_BRADLEY;
	speed = 30;
	width = 72;
	height = 40;
	setHealth(BRADLEY_HP);
}

void Bradley::move(float t)
{
	if (isStationary)return;
	if (movingRight)x += (int)speed * t;
	else if (movingLeft)x -= (int)(speed * t);
}

void Bradley::attack()
{
	//entitymanager spawns a misssile
	//ballistic missile high arc towards the player
}

void Bradley::update(float t)
{
	if (!active)return;
	move(t);
	updateDamageState(t);
	fireTimer += t;
	if (fireTimer >= fireInterval)
	{
		fireTimer = 0;
		attack();
	}
}

void Bradley::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;
	if (sx + width<0 || sx>SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;
	Renderer::drawTile(TEX_SOLID, sx, sy);
	//texx-solod be replaced by bradley sprite indx
}

EnemySub::EnemySub() :range(500.0f), fireTimer(0.0f), fireInterval(3.5f)
{
	type = ENEMY_SUB;
	speed = 50;
	width = 80;
	height = 36;
	setHealth(ENEMY_SUB_HP);
}

void EnemySub::move(float t)
{
	if (movingRight)x += (int)(speed * t);
	if (movingLeft)x -= (int)(speed * t);
	y += (int)(velocityY * t);
}

void EnemySub::attack()
{
	//straight projectile towards the player
}

void EnemySub::update(float t)
{
	if (!active)return;
	move(t);
	updateDamageState(t);
	fireTimer += t;
	if (fireTimer >= fireInterval)
	{
		fireTimer = 0;
		attack();
	}
}

void EnemySub::render(int cx, int cy)
{
	if (!active)return;
	int sx = x - cx;
	int sy = y - cy;
	if (sx + width<0 || sx>SCREEN_W)return;
	if (sy + height<0 || sy>SCREEN_H)return;
	Renderer::drawTile(TEX_ENEMY_SUB, sx, sy);
	//texx-solod be replaced by enemy sub sprite indx
}