#pragma once
#include"Constants.h"
#include <array>
#include <vector>
#include <map>
#include <random>
class LevelManager;
class PerlinNoise
{
	void initPermutation();
	double fade(double t)const;
	double lerp(double a, double b, double t)const;
	double grad(int hash, double x, double y, double z)const;
	int p[512];
	int seed;
public:
	PerlinNoise(int seed);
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
};

class  AmplifiedProfile :public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
};

class FlatProfile :public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
};

class NormalProfile : public PerlinNoiseProfile
{
public:
	float getHeight(const PerlinNoise& noise, float x)const;
	int getOctaves()const;
	float getPersistence()const;
	float getLacunarity()const;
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

class Level
{
public:
	char** map = nullptr;
    LevelManager* generator = nullptr;
    std::map<std::pair<int,int>,char> edits;
    mutable std::array<int, LEVEL_W> cachedCols{};
    int groundRow(int col) const;
    int reinforcementX(int plannedX, int playerX) const;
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
	float* terrainHeight;
};

class LevelManager
{
    friend class MissionArchive;
	Level lvls[MAX_LEVELS]{};
	Level* currentLvl;
	int currentLvlIdx;
	int gameMode;

	PerlinNoiseProfile* profile;
	PerlinNoise* noise;
	int generateHeightAt(int col);
	void placeBiomeBlocks(Level* lvl, int col, int groundY, int seaY);

	int scrollX, scrollY, screenX, screenY;

	std::vector<Crater> craters;

	void triggerRain();
	void stopRain();
	void fillCrater(Crater& crater, float t);
	void handleRain(float t);
	void recordCrater(int x, int y, int w, int d);
	void fillColumn(Level* lvl, int col, int groundY, int seaY);
	float fractalHeight(float x);
	int groundYGen(int col);

	std::minstd_rand weather{42};
	bool raining;
	float rainTimer;
	float rainDur;
    float sceneTime=0;


	int cameraX, cameraY;


public:
	LevelManager();
	~LevelManager();
	void init(int gameMode, int seed, unsigned weatherSeed = 0);
	bool loadLvl(int idx);
	void unloadLvl();
	void update(float);
	void render();
	void scrollCamera(int dx, int dy);
	void generateCompaignPart(int pX);
	int getBiomeAt(int x, int y);
	bool isDestructible(int x, int y);
	void destroyBlocks(int x, int y, int r);
	float getGroundHeight(float wx);
	bool isRaining()const { return raining; }
	void applyPerlinNoise(PerlinNoiseProfile* profile);
	Level* getCurrentLvl() { return currentLvl; }
	int getCamX()const { return cameraX; }
	int getCamY()const { return cameraY; }
	int getGameMode()const { return gameMode; }
	int getBiomeAt(int x)const;
	bool isDestructible(int col, int row)const;
	int campaignRow(int col) const;
};

