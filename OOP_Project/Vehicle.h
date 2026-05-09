#pragma once
#include"Constants.h"
#include"Entity.h"

class PlayerSoldier;

class Vehicle :public DamagableEntity
{
protected:
	int type;
	//int count;
	int speed;
	bool movingRight;
	bool movingLeft;
	PlayerSoldier* pilot;
public:
	Vehicle();
	virtual~Vehicle() {}


	virtual void enter(PlayerSoldier*p) = 0;
	virtual void exit() = 0;
	virtual void move(float x) = 0;
	virtual void attack() = 0;
	virtual void update(float x) = 0;
	virtual void render(int camX, int camY) = 0;

	virtual void transitionToMetal() {}
	virtual void transitionToFlyer() {}
	virtual void transitionToMariner() {}

	bool hasPilot()const { return pilot != nullptr; }
	PlayerSoldier* getPilot()const { return pilot; }
	int getVehicleType()const { return type; }
	bool getMovingRight()const { return movingRight; }
	bool getMovingLeft()const { return movingLeft; }
};


class PlayerVehicle :public Vehicle
{
protected:
	int type;
public:
	virtual void move(float t) = 0;
	virtual void attack() = 0;
};

class EnemyVehicle : public DamagableEntity
{
protected:
	int type;
	int speed;
	bool movingRight;
	bool movingLeft;

public:
	EnemyVehicle();
	virtual ~EnemyVehicle() {}

	virtual void move(float t) = 0;
	virtual  void attack() = 0;
	virtual void update(float t) = 0;
	virtual void render(int camX, int camY) = 0;

	int getEnemyVehicleType()const { return type; }

	
};



class GroundVehicle :public Vehicle
{
protected:
	float bulletSpeed;
public:
	GroundVehicle();
	virtual ~GroundVehicle() {}
};

class AerialVehicle :public Vehicle
{
protected:
	float flyHeight;
	int missileCount;
public:
	AerialVehicle();
	virtual ~AerialVehicle() {}
};

class AquaticVehicle :public Vehicle
{
protected:
	int missileType;
	int missilePerType;
public:
	AquaticVehicle();
	virtual ~AquaticVehicle() {}
};

class MetalSlugBullet :public Entity
{
	bool right;
	bool vertical;
	float speed;
	int damage;
	bool active;
public:
	MetalSlugBullet();
	void update(float t);
	void  set(int sx, int sy, bool right, bool up);
	void render(int cx, int cy);
	///bool isProjectile()const { return true; }
};
class MetalSlug :public GroundVehicle
{
	int fireTimer;
	float fireRate;
	float angle;
	bool isFiring;

	int state;

	int currentFrame;
	int maxFrames;
	float frameTimer;
	float frameRate;

	int animFrameW[ANIMATION_COUNT];
	int animFrameH[ANIMATION_COUNT];
	int animMaxFrames[ANIMATION_COUNT];
	float animFPS[ANIMATION_COUNT];
	
	bool shootingUp;
	bool shootingDown;

	MetalSlugBullet bullets[MAX_BULLETS];
	int bulletCount;
	//struct AnimationData
	//{
	//	int frameW;
	//	int frameH;
	//	int frameCount;
	//	float fps;
	//};
	//AnimationData animTable[8];

	void setupAnimationTable();
	void transitionAnimation(int next);
	void updateAnimation(float t);
	void updateBullets(float t);
	void spawnBullet();
	void renderBullets(int cx, int cy);
public:
	MetalSlug();
	virtual ~MetalSlug();

	void enter(PlayerSoldier* p)override;
	void exit()override;
	void move(float t)override;
	void attack()override;
	void update(float t)override;
	void render(int camX, int camY)override;

	void handleInput();
	void setAngle(float a) { angle = a; }
	float getAngle()const { return angle; }
	void startFiring() { isFiring = true; }
	void stopFiring() { isFiring = false; }
};

class SlugFlyer :public AerialVehicle
{
	float fireTimer;
	float fireRate;
	bool isFiring;
public:
	SlugFlyer();
	virtual ~SlugFlyer() {}

	void enter(PlayerSoldier* p);
	void exit();
	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);
	void fireMissile();
	int getRemainingMissiles()const { return missileCount; }

};

class SlugMariner :public AquaticVehicle
{
	int ammoPerType[3];
	bool isFiring;
	float fireTimer;
	float fireRate;
public:
	SlugMariner();
	virtual ~SlugMariner() {}

	void enter(PlayerSoldier* p);
	void exit();
	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);

	void fireMissile(int type);
	int getAmmo(int type)const;
};


class AmbiguousSlug :public Vehicle
{
	SlugMariner* water;
	SlugFlyer* air;
	MetalSlug* ground;
	Vehicle* currentVehicle;
	int currentState;
	void syncPilotToActive();
public:
	AmbiguousSlug();
 virtual ~AmbiguousSlug();

	void enter(PlayerSoldier* p);
	void exit();
	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);

	void transitionToMariner();
	void transitionToFlyer();
	void transitionToMetal();

	int getState()const { return currentState; }
};

class EnemySub :public EnemyVehicle
{
	float range;
	float fireTimer;
	float fireInterval;
public:

	EnemySub();
	virtual ~EnemySub() {}

	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);

	float getRange()const { return range; }
};

class FlyingTara :public EnemyVehicle
{
	float flyHeight;
	int grenadeTimer;
	float grenadeInterval;
	bool isAbovePlayer;
	float targetX;

public:
	FlyingTara();
	virtual ~FlyingTara() {}

	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);

	void setTargetX(float x) { targetX = x; }
	void setAbovePlayer(bool a) { isAbovePlayer = a; }
};

class Bradley :public EnemyVehicle
{
	float range;
	float fireTimer;
	float fireInterval;
	bool isStationary;

public:
	Bradley();
	virtual ~Bradley() {}

	void move(float t);
	void attack();
	void update(float t);
	void render(int camX, int camY);

	float getRange()const { return range; }
};
