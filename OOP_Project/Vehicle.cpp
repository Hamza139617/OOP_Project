#include"Vehicle.h"
#include"Constants.h"
#include"Entity.h"
#include"Soldier.h"
class Vehicle:public Entity
{
protected:
	int count;
	int hp;
	int speed;
	bool isActive;
	bool movingRight;
	bool movingLeft;
	PlayerSoldier* pilot;
public:
	virtual void enter() = 0;
	virtual void exit() = 0;
};

class PlayerVehicle :public Vehicle
{
protected: 
	int type;
public:
	virtual void move() = 0;
	virtual void attack() = 0;
};

class EnemyVehicle : public Vehicle
{
protected:
	int type;
};

class SlugMariner :public PlayerVehicle
{
protected:
	int missileType;
	void move();
	void attack();
};

class SlugFlyer :public PlayerVehicle
{
	protected:
		float flyHeight;
		int missileCount;
public:
	void move();
	void attack();

};

class MetalSlug :public PlayerVehicle
{
protected:
	float bulletSpeed;
public:
	void move();
	void attack();

};

class AmbiguousSlug :public SlugMariner, SlugFlyer, MetalSlug
{
protected:
	SlugMariner* mariner;
	SlugFlyer* flyer;
	MetalSlug* metal;
	Vehicle* currentVehicle;
public:
	void move();
	void attack();

	void transitionToMariner();
	void transitionToFlyer();
	void transitionTometal();

};

class EnemySub :public EnemyVehicle
{
protected:
	float range;
};

class FlyingTara :public EnemyVehicle
{
	float flyHeight;
	int grenadeSpam;
};

class Bradley :public EnemyVehicle
{
	float range;
};

