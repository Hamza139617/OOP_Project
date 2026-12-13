#pragma once
#include "Constants.h"
#include <vector>
#include <array>
#include <random>
#include <optional>
#include "Neat.h"
#include "MissionAudio.h"
class LevelManager;

class Level;


class Firearm;

class PlayerSoldier;
class Vehicle;

struct EntityRect
{
	int x, y, width, height;
	bool overlaps(const EntityRect& other)const
	{
		return x<other.x + other.width && x + width>other.x && y<other.y + other.height && y + height>other.y;
	}
};


enum class AttackKind { Bullet, Rocket, Flame, Beam, Grenade, FireBomb, FirePool, Knife, BeamTrail, Burst,
                        FlameStream, FlameTrail };
struct Attack {
    AttackKind kind;
    float x, y, vx, vy, damage, radius, life;
    bool hostile = false, piercing = false, airborne = false;
    float pulse = 0;
};

class Entity
{
    friend class MissionArchive;
private:
	const Level* collisionLevel = nullptr;
	float remainderX = 0;
	float remainderY = 0;
	bool onGround = false;

protected:
	void moveWithTerrain(float dt, bool allowStep = false);
	const Level* getCollisionLevel() const { return collisionLevel; }
	bool advanceShot(float& shotX, float shotY, float speed, float dt, float range) const;

	int x, y, width, height, type;
	float velocityX, velocityY;
	bool active, facingRight;

	// default storage for virtual reference-returning getters to avoid
	// returning references to temporaries (undefined behavior).
	int defaultHealth;
	bool defaultIsFire;
	bool defaultInVehicle;
	bool defaultShowBullet;
	Firearm* df;
	bool defaultFree;
public:
    Entity() :x(0), y(0), width(16), height(16), type(0), velocityX(0.0f), velocityY(0.0f), active(true), facingRight(true),
		defaultHealth(0), defaultFree(false), defaultIsFire(false), defaultInVehicle(false), defaultShowBullet(false), df(nullptr) {}
	virtual ~Entity() {}
    virtual bool& getIsFire() { return defaultIsFire; }
	virtual void update(float dt) = 0;
	virtual  void render(int camX, int camY) = 0;
	virtual void bulletHit(int dmg, int right) {}
	virtual void addWeapon(Firearm* weapon) {}
	virtual Firearm* getFireArm() { return df; }
	virtual void flameHit(int dmg) {}
	virtual void collideWithPlayer(int indx) {}
	virtual void playerNearby(int indx) {}
	virtual bool isEnemy()const { return false; }
	virtual bool isPlayer()const { return false; }
	virtual bool isVehicle()const { return false; }
	virtual bool isProjectile()const { return false; }
	virtual bool isBoss()const { return false; }
	virtual void moveTowardPlayer(int x) {}
	virtual int getType() const { return type; }
	virtual bool getMeleeAttack() const { return true; }
	virtual bool& getIsFree() { return defaultFree; }
    virtual bool& getInVehicle()  { 
		return defaultInVehicle; }
	virtual void enterExit(PlayerSoldier* player) { return; }
	virtual PlayerSoldier* getPlayerSoldier() { return nullptr; }
    virtual bool& getShowBullet() { return defaultShowBullet; }
	

	virtual bool getFace() const { return true; }


	// this will help me in damage mechanism

	virtual int getBulletWidth() const { return 0; } // this is for the image width
	virtual int getBulletHeight() const { return 0; } // this is for the image height
	virtual int getBulletX() const { return 0; }
	virtual int getBulletY() const { return 0; }



	virtual int& getX() { return x; }
	virtual int getY()const { return y; }
	virtual int getW()const { return width; }
	virtual int getH()const { return height; }
	bool activeNow() const {return active;}
	bool& isActive() { return active; }
	bool isFacingRight()const { return facingRight; }
	virtual bool checkOccupier() const { return true; }
    virtual int& getHealth() { return defaultHealth; }

	void setActive(bool x)
	{
		active = x;
	}
	void setVel(float x, float y)
	{
		velocityX = x; velocityY = y;
	}
	void setPos(int x, int y)
	{
		this->x = x; this->y = y;
		remainderX = remainderY = 0;
		onGround = false;
	}

	void setCollisionLevel(const Level* level) { collisionLevel = level; }
	void placeOnTerrain(const Level& level, int spawnX);
	bool tryPlace(const Level& level, int newX, int newY);
	bool isOnGround() const { return onGround; }

	float getSpeedX() const { return velocityX; }
	float getSpeedY() const { return velocityY; }

	void setSize(int w, int h)
	{
		width = w;
		height = h;
	}
	void setFacing(bool x) { facingRight = x; }
	void addVel(float x, float y)
	{
		velocityX += x; velocityY += y;
	}
	EntityRect getBounds()const
	{
		EntityRect r;
		r.x = x; r.y = y; r.width = width; r.height = height;
		return r;
	}
	std::vector<Attack> outgoing;
    float dormant = 0;
    int entityId = 0;
    bool seen=false, reserved=false, contactHeld=false;
    float pursuitTime=0, reservedTime=0;
    int pursuitOffset=0;
    float pace=1;
    bool neuralControl=false;
    neat::Outputs intent{};
    float decisionWait=0;
    bool minion = false, retreating = false, fused = false;
    bool parachute = false, landedPara = false, phaseTwo = false, grudge = false, wounded = false;
    float contactWait = 0, fractionalDamage = 0, attackWait = 1.f, attackRangeScale = 1.f;
    virtual void attackAt(Entity& target, float dt) {}
    void emit(AttackKind kind, float angle, float speed, float damage, float radius = 0, float life = 1.6f);
    void applyGravity(float x)
	{
		velocityY += GRAVITY * x;
		//y += (int)(speedY * x);
	}

};



struct BattleStats { float damageDealt=0, damageTaken=0; int playerShots=0, enemyShots=0; };
struct PickupReport {
    int food=0, rescued=0, crates=0, grenades=0, fireBombs=0;
};

struct ImpactFlash {
    float x, y, age, direction;
    int kind;
    bool right;
};

class EntityManager
{
    friend class MissionArchive;

	private:
		std::vector<Entity*> entities;
		int score = 0;
        int nextId = 1;
        float counterattack=0, reserveArrival=0;
        std::vector<Attack> shots;
        std::vector<ImpactFlash> flashes;
        void flash(float x, float y, int kind, bool right = true, float direction = 0);
        void collectPickups(PlayerSoldier& player, Vehicle* occupied, std::vector<Entity*>& drops);
        std::minstd_rand random{42};
        std::array<int, 128> kills{};
        std::optional<neat::Network> enemyNet;
        LevelManager* terrain = nullptr;
        void resolveAttacks(float dt, const Level& level, Entity& target, PlayerSoldier& soldier, std::vector<Entity*>& drops);
        bool hitEnemy(Entity& enemy, const Attack& hit, std::vector<Entity*>& drops);

public:
	EntityManager() = default;
    bool reserveReturned = false;
    void delayReserve(float seconds) { reserveArrival = std::max(reserveArrival,seconds); }
    BattleStats battle;
    PickupReport pickups;
    SoundEvents soundEvents;
    void cue(SoundCue c) { soundEvents.set(size_t(c)); }
    void useOpponent(const neat::Genome& g){enemyNet.emplace(g);}
    void useTerrain(LevelManager* value) { terrain = value; }
    const auto& actors() const {return entities;}
    const auto& projectiles() const { return shots; }
    int killCount(int kind) const { return kills.at(kind); }
    void clearShots() { shots.clear(); flashes.clear(); }
    void renderShots(int camX, int camY) const;
	EntityManager(const EntityManager&) = delete;
	EntityManager& operator=(const EntityManager&) = delete;

	int getScore() const { return score; }
	int& scoreField() { return score; }
	void detach(Entity* entity);

	Entity* getEntity(int i) {
		if (i >= 0 && i < getCount()) return entities[i];
		return nullptr;
	}

	~EntityManager() {
		
		for (int i = 0; i < getCount(); i++) {
			delete entities[i];
		}


	}

	void add(Entity* e) {
		e->entityId = nextId++;
		entities.push_back(e);
	}

	void update(float dt, const Level* level);
	void remove(Entity* entity);

	void render(int camX, int camY) {

		for (int i = 0; i < getCount(); i++) {
			if (!entities[i]->isPlayer() && entities[i]->isActive() && !entities[i]->reserved && (entities[i]->dormant <= 0 || entities[i]->getType()==30)) entities[i]->render(camX, camY);
		}

		for(auto* entity:entities)if(entity->isActive() && entity->isPlayer())entity->render(camX,camY);
		renderShots(camX, camY);
	}

	void cleanup(const Entity* retained);

	int getCount() const { return static_cast<int>(entities.size()); }

};







class DamagableEntity:public Entity
{
    friend class MissionArchive;
protected:
	int health;
	int maxHealth;
	int damageState;
	float stateTimer;
public:
	DamagableEntity();
	virtual bool takeDamage(int dmg);
	void updateDamageState(float t);
	bool isDead()const;
	int getHealth()const;
	int getMaxHealth()const;
	int getDamageState()const;
	void setHealth(int hp);
	void revive() { health = maxHealth; damageState = HEALTHY; stateTimer = 0; active = true; }
	void heal(int hp);
};
