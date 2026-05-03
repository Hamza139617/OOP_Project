#pragma once

class EntityManager
{

};
const int HEALTHY = 0, INJURED = 1, CRITICAL = 2, DEAD = 3;
const int AMPLIFIED = 0, FLAT = 1, NORMAL = 2;

struct Rect
{
	int x, y, width, height;
	bool overlaps(const Rect& other)const
	{
		return x<other.x + other.width && x + width>other.x && y<other.y + other.height && y + height>other.y;
	}
};
class Entity
{
protected:
	int x, y, width, height, type;
	bool active;
public:
	Entity() :x(0), y(0), width(16), height(16), type(0), active(true) {}
	virtual ~Entity() {}
	virtual void update(float dt) = 0;

	int getX()const { return x;}
	int getY()const { return y; }
	int getW()const { return width; }
	int getH()const { return height; }
	int getType()const { return type; }
	bool isActive()const { return active; }

	void setActive(bool x)
	{
		active = x;
	}
	void setPos(int x, int y)
	{
		this->x = x; this->y = y;
	}
	void setSize(int w, int h)
	{
		width = w;
		height = h;
	}
	Rect getBounds()const
	{
		return { x,y,width,height };
	}
};



class DamagableEntity:public Entity
{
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
};

class PerlinNoise
{
	void initPermutation();
	double fade(double t)const;
	double lerp(double a, double b, double t)const;
	double grad(int hash, double x, double y, double z)const;
	int p[512];
	int seed;
public:
	PerlinNoise(int seed = 42);
	double noise(double x, double y, double z)const;
	
};

class PerlinNoiseProfile
{
public:
	virtual ~PerlinNoiseProfile() {}
	virtual float getHeight(const PerlinNoise& noise, float x)const = 0;
	virtual int getOctaves()const = 0;
	virtual float getPersistence()const = 0;
	virtual float getLacunarity()const = 0;
	virtual float getPeakAmp()const = 0;
	virtual float getOceanDepth()const = 0;
};

class  AmplifiedProfile :public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
	float getPeakAmp()const;
	float getOceanDepth()const;
};

class FlatProfile :public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
	float getPeakAmp()const;
	float getOceanDepth()const;
};

class NormalProfile : public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
	float getPeakAmp()const;
	float getOceanDepth()const;
};


class LvlProfileMaker
{
public:
	static PerlinNoiseProfile* createProfile(int type);
};

struct Crater
{
	int x, y, width, depth;
	float exposedTimer;
	bool filled;
};

struct Level
{
	char** map;
	int width, height;
	int aerialEnd;
	int plainsEnd;
	int seaLvl;
	int infantryBatches;
	int aerialBatches;
	int undeadBatches;
	int alienBatches;
	int taraBatches;
	int bradleyCount;
	int subCount;
	int powPerBiome;
	bool isBossLvl;
	void allocate(int w, int h);
	void freeMap();
	char getBlock(int col, int row)const;
	void setBlock(int col, int row, char c);
	bool  isBottomRow(int row)const;
	int getBiomeAt(int col)const;
};
const int MAX_LEVELS = 4;
const int MAX_CRATERS=64;

class LevelManager
{
	Level lvls[MAX_LEVELS];
	Level* currentLvl;
	int currentLvlIdx;
	int gameMode;
	LvlProfileMaker* profileFactory;
	PerlinNoiseProfile* activeProfile;
	PerlinNoise noise;
	PerlinNoiseProfile* profile;
	int generateHeightAt(int col);
	void placeBiomeBlocks(Level* lvl, int col, int groundY, int seaY);

	int scrollX, scrollY, screenX, screenY;
	bool raining;
	int rainTimer;
	Crater craters[MAX_CRATERS];
	int craterCount;
	void recordCrater(int x, int y, int w, int d);
	void handleRain(float t);
	int rainInterval;

	int rainDur;
	int bottomLyrY;
	int cameraX, cameraY;
	static const int CHUNK_WIDTH;
	int minPart, maxPart;
	bool campaignDone;
public:
	LevelManager();
	~LevelManager();
	void init(int gameMode, int noiseSeed = 42);
	bool loadLvl(int idx);
	void unloadLvl();
	void update();
	void render();
	void scrollCamera(int dx, int dy);
	void generateCompaignPart(int pX);
	int getBiomeAt(int x, int y);
	bool isDestructible(int x, int y);
	void destroyBlocks(int x, int y, int r);
	void fillCrater(int idx, float t);
	void triggerRain();
	void stopRain();
	bool isRaining()const;
	void applyPerlinNoise(PerlinNoiseProfile* profile);
	Level* getCurrentLvl();
	int getCamX()const;
	int getCamY()const;
	int getGameMode()const;
	int getBiomeAt(int x, int y)const;
	bool isDestructible(int col, int row)const;
	bool isCampaignDone()const;
};

const int LevelManager::CHUNK_WIDTH = 64;

class Level
{

};