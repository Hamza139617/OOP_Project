#include"LevelManager.h"
#include<cstdio>
#include<cmath>
#include"Constants.h"
#include<iostream>
void Level::allocate(int w, int h)
{
	width = w; height = h;
	map = new char* [h];
	for (int i = 0; i < h; i++)
	{
		map[i] = new char[w];
		for (int j = 0; j < w; j++) map[i][j] = BLOCK_AIR;
	}
}

void LevelManager::unloadLvl()
{
	currentLvl = nullptr;
	currentLvlIdx = -1;
}

void Level::freeMap()
{
	if (!map)return;
	for (int i = 0; i < height; i++)
		delete[] map[i];
	delete[] map;
	map = nullptr;
}
char Level::getBlock(int col, int row)const
{
	if (col < 0 || col >= width || row < 0 || row >= height)return BLOCK_AIR;
	return map[row][col];
}



int Level::getBiomeAt(int col)const
{
	if (col < aerialEnd)return BIOME_AERIAL;
	if (col < plainsEnd)return BIOME_PLAINS;
	return BIOME_AQUATIC;
}

void Level::setBlock(int col, int row, char val)
{
	if (col < 0 || col >= width || row < 0 || row >= height)
	{
		return;
	}
	map[row][col] = val;
}
PerlinNoise::PerlinNoise(int seed) :seed(seed)
{
	initPermutation();
}

void swap(int& a, int& b)
{
	int t = a; a = b; b = t;
}
void PerlinNoise::initPermutation()
{
	srand(seed);
	for (int i = 0; i < 256; i++)
	{
		p[i] = i;
	}
	for (int i = 255; i > 0; i--)
	{
		int j = rand() % (i + 1);
		swap(p[i], p[j]);
	}
	for (int i = 0; i < 256; i++)
	{
		p[256 + i] = p[i];
	}
}

double PerlinNoise::fade(double t)const
{
	return 6 * t * t * t * t * t - 15 * t * t * t * t + 10 * t * t * t;
}

double PerlinNoise::lerp(double a, double b, double t)const
{
	return a + t * (b - a);
}

double PerlinNoise::grad(int hash, double x, double y, double z)const
{
	int h = hash & 15;
	double u = h < 8 ? x : y;
	double v = h < 4 ? y : h == 12 || h == 14 ? x : z;
	return ((h & 1) ? -u : u) + ((h & 2) ? -v: v);
}

double PerlinNoise::noise(double x, double y, double z)const
{
	int cX = (int)x % 255;
	int cY = (int)y % 255;
	int cZ = (int)z % 255;
	x -= (int)x;
	y -= (int)y;
	z -= (int)z;

	double u = fade(x);
	double v = fade(y);
	double w = fade(z);

	int A = p[cX] + cY;
	int AA = p[A] + cZ;
	int AB = p[A + 1] + cZ;
	int B = p[cX + 1] + cY;
	int BA = p[B] + cZ;
	int BB = p[B + 1] + cZ;

	return lerp(
		lerp(
		lerp(grad(p[AA],x,y,z),grad(p[BA],x-1,y,z),u),
		lerp(grad(p[AB],x,y-1,z),grad(p[BB],x-1,y-1,z),u),
		v
	),
		lerp(
		lerp(grad(p[AA+1],x,y,z-1),grad(p[BA+1],x-1,y,z-1),u),
		lerp(grad(p[AB+1],x,y-1,z-1),grad(p[BB+1],x-1,y-1,z-1),u),
			v),
		w
		);
}

static double fractalNoise(const PerlinNoise& noise, double x, double y, int octaves, float persistence, float lacunarity)
{
	double val = 0;
	double amp = 1;
	double freq = 1;
	double maxVal = 0;
	for (int i = 0; i < octaves; i++)
	{
		val += noise.noise(x * freq, y * freq, 0) * amp;
		maxVal += amp;
		amp *= persistence;
		freq *= lacunarity;
	}
	return val / maxVal;

}

float AmplifiedProfile::getHeight(const PerlinNoise& noise, float x)const
{
	double n = fractalNoise(noise, x * 0.005, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	n = pow(n, 0.6);
	return 3 + n * 44;
}

float FlatProfile::getHeight(const PerlinNoise& noise, float x)const
{
	double n = fractalNoise(noise, x * 0.003, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	return 25 + n * 13;
}

float NormalProfile::getHeight(const PerlinNoise& noise, float x)const
{
	double n = fractalNoise(noise, x * 0.004, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	return 10 + n * 40;
}
int AmplifiedProfile::getOctaves()const
{
	return 6;
}
float AmplifiedProfile::getPersistence()const { return 0.6; }
float AmplifiedProfile::getLacunarity()const { return 2.2; }

int FlatProfile::getOctaves()const
{
	return 3;
}
float FlatProfile::getPersistence()const { return 0.3; }
float FlatProfile::getLacunarity()const { return 1; }

int NormalProfile::getOctaves()const
{
	return 4;
}
float NormalProfile::getPersistence()const { return 0.45; }
float NormalProfile::getLacunarity()const { return 2; }

PerlinNoiseProfile* LvlProfileMaker::createProfile(int type)
{
	switch (type)
	{
	case AMPLIFIED: return new AmplifiedProfile();
	case FLAT:return new FlatProfile();
	case NORMAL:return new NormalProfile();
	default:
		std::cout << "Unknown profile, defaulting to normal" << std::endl;
		return new NormalProfile();
	}
}

LevelManager::LevelManager() :currentLvl(nullptr), currentLvlIdx(-1), gameMode(SURVIVAL),
cameraX(0), cameraY(0), noise(nullptr ), profile(nullptr), raining(false), rainTimer(60), rainDur(0), rainInterval(0),
craterCount(0) 
{
	for (int i = 0; i < MAX_LEVELS; i++)
	{
		lvls[i].map = nullptr;
	}
}

LevelManager::~LevelManager()
{
	for (int i = 0; i < MAX_LEVELS; i++)
	{
		lvls[i].freeMap();
	}
	delete noise;
	delete profile;
}

void LevelManager::init(int mode, int seed)
{
	gameMode = mode;
	delete noise;
	noise = new PerlinNoise(seed);
	delete profile;
	LvlProfileMaker l;
	profile = l.createProfile(NORMAL);
}

bool LevelManager::loadLvl(int indx)
{
	if (indx < 0 || indx >= MAX_LEVELS)return false;
	unloadLvl();
	Level& lvl = lvls[indx];
	lvl.allocate(LEVEL_W, LEVEL_H);
	lvl.aerialEnd = LEVEL_W / 3;
	lvl.plainsEnd = (LEVEL_W * 2) / 3;
	lvl.seaLvl = LEVEL_H - 12;
	for (int i = 0; i < LEVEL_W; i++)
	{
		lvl.setBlock(i, LEVEL_H - 1, BLOCK_INDESTRUCTIBLE);
	}
	for (int i = 0; i < LEVEL_W; i++)
	{
		int biome = lvl.getBiomeAt(i);
		int gy;
		if (biome == BIOME_AERIAL)
			gy = 5 + (int)(8 * sin(i * 0.15));
		else if (biome == BIOME_PLAINS)
			gy = 26 + (int)(4 * sin(i * 0.08));
		else
			gy = lvl.seaLvl + 3;
		if (gy < 2)gy = 2;
		//fillColumn(&lvl, i, gy, lvl.seaLvl);
		switch (indx)
		{
		case 0:
			lvl.infantryBatches = 2;
			lvl.aerialBatches = 1;
			lvl.undeadBatches = 2;
			lvl.alienBatches = 1;
			lvl.taraBatches = 2;
			lvl.bradleyCount = 0;
			lvl.subCount = 1;
			lvl.powPerBiome = 1;
			lvl.isBossLvl = false;
			break;

		}
	}
}
