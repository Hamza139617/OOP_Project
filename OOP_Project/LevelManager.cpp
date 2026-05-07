#include"LevelManager.h"
#include<cstdio>
#include"Renderer.h"
#include"Constants.h"
#include<iostream>
#include<SFML/Graphics.hpp>
#include<cmath>
//double floor(double x)
//{
//	int intPart = (int)x;
//	if (x < 0 && x != intPart)return intPart - 1;
//	return intPart;
//}
//
//long int factorial(int n)
//{
//	long int fact = 1;
//	for (int i = 1; i <= n; i++)
//	{
//		fact *= i;
//	}
//	return fact;
//}
//
//double pow(double x, double n)
//{
//	if (x < 0)return 0;
//	double lnx = 0;
//	double y = (x - 1.0) / (x + 1.0);
//	double y_y = y * y;
//	double term = y;
//	for (int i = 0; i < 20; i++)
//	{
//		lnx += term / (2 * i + 1);
//		term *= y_y;
//	}
//	lnx *= 2;
//	double arg = n * lnx;
//
//	double power = 1;
//	double res = 1;
//	long long fact = 1;
//	for (int i = 1; i <= n; i++)
//	{
//		power *= arg;
//		fact *= i;
//		res += power/fact;
//	}
//	return res;
//}
//
//double sin(double x)
//{
//	x = x - TWO_PI * floor(x / TWO_PI);
//	if (x > PI)x -= TWO_PI;
//	double res = 0;
//	int s = 1;
//	for (int i = 1; i <= 9; i+=2)
//	{
//		res += s * (pow(x, i) / factorial(i));
//		s *= -1;
//	}
//	return res;
//}

void Level::allocate(int w, int h)
{
	width = w; height = h;
	map = new char* [h];
	for (int i = 0; i < h; i++)
	{
		map[i] = new char[w];
		for (int j = 0; j < w; j++) map[i][j] = BLOCK_AIR;
	}
	terrainHeight = new float[w];
}

bool  Level::isBottomRow(int row)const
{
	return row == height - 1;
}


void Level::freeMap()
{
	if (!map)return;
	for (int i = 0; i < height; i++)
		delete[] map[i];
	delete[] map;
	map = nullptr;
	delete[]terrainHeight;
	terrainHeight = nullptr;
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
	if (map[row][col] == BLOCK_INDESTRUCTIBLE)return;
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
	int cX = ((int)floor(x) & 255);
	int cY = ((int)floor(y) & 255);
	int cZ = ((int)floor(z) & 255);

	x -= floor(x);
	y -= floor(y);
	z -= floor(z);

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
	double n = fractalNoise(noise, x * 0.02, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	n = pow(n, 1.3);
	return (float)(20 + n * 22);
}

float FlatProfile::getHeight(const PerlinNoise& noise, float x)const
{
	double n = fractalNoise(noise, x * 0.01, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	return (float)(36 + n * 4);
}

float NormalProfile::getHeight(const PerlinNoise& noise, float x)const
{
	double n = fractalNoise(noise, x * 0.04, 0, getOctaves(), getPersistence(), getLacunarity());
	n = (n + 1) * 0.5;
	n = std::pow(n, 1.1);
	return (float) (28 + n * 14);
}

int AmplifiedProfile::getOctaves()const
{
	return 6;
}
float AmplifiedProfile::getPersistence()const { return 0.55; }
float AmplifiedProfile::getLacunarity()const { return 2; }

int FlatProfile::getOctaves()const
{
	return 3;
}
float FlatProfile::getPersistence()const { return 0.3; }
float FlatProfile::getLacunarity()const { return 1.8; }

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
	default:return new NormalProfile();

	}
}

static float survivalGroundY(int col, int aerialEnd, int plainsEnd, int seaLvl)
{
	const int BLEND_W = 12;
	float gyAerial = 5.0f + 8.0f * (float)sin(col * 0.15);
	float gyPlains = 36.0f + 4.0f * (float)sin(col * 0.08);
	float gyAquatic = (float)(seaLvl + 3);

	if (gyAerial < 1.0f)gyAerial = 1.0f;
	if (col < aerialEnd - BLEND_W) return gyAerial;
	if (col < aerialEnd + BLEND_W)
	{
		float t = (float)(col - (aerialEnd - BLEND_W)) / (float)(2 * BLEND_W);
		if (t < 0)t = 0;
		if (t > 1)t = 1;
		t = t * t * (3.0f - 2.0f * t);
		return gyAerial + t * (gyPlains - gyAerial);
	}
	if (col < plainsEnd - BLEND_W)return gyPlains;
	if (col < plainsEnd + BLEND_W)
	{
		float t = (float)(col - (plainsEnd - BLEND_W)) / (float)(2 * BLEND_W);
		if (t < 0)t = 0;
		if (t > 1)t = 1;
		t = t * t * (3.0f - 2.0f * t);
		return gyPlains + t * (gyAquatic - gyPlains);
	}
	return gyAquatic;
}

LevelManager::LevelManager(): currentLvl(nullptr), currentLvlIdx(-1), gameMode(SURVIVAL),
cameraX(0), cameraY(0), noise(nullptr), profile(nullptr), raining(false), rainTimer(60), rainDur(0), rainInterval(60),
craterCount(0), scrollX(0), scrollY(0), screenX(0), screenY(0)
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
	profile = LvlProfileMaker::createProfile(NORMAL);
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
	//float heights[LEVEL_W];
	//for (int i = 0; i < LEVEL_W; i++)
	//{
	//	heights[i] = generateHeightAt(i);
	//	if (heights[i] < 2)heights[i] = 2;
	//	if (heights[i] > LEVEL_H - 3)heights[i] = LEVEL_H - 3;
	//	//lvl.map[LEVEL_H - 1][i] = BLOCK_INDESTRUCTIBLE;
	//}
	///*for (int i = 0; i < LEVEL_W; i++)
	//{
	//	int biome = lvl.getBiomeAt(i);
	//	int gy;
	//	if (biome == BIOME_AERIAL)
	//		gy = 5 + (int)(8 * sin(i * 0.15));
	//	else if (biome == BIOME_PLAINS)
	//		gy = 26 + (int)(4 * sin(i * 0.08));
	//	else
	//		gy = lvl.seaLvl + 3;
	//	if (gy < 2) gy = 2;
	//	fillColumn(&lvl, i, gy, lvl.seaLvl);
	//}*/
	////for (int i = 0; i < LEVEL_W; i++)
	////{
	////	//float fgy = survivalGroundY(i, lvl.aerialEnd, lvl.plainsEnd, lvl.seaLvl);
	////	int groundY = generateHeightAt(i);
	////	if (groundY < 2)groundY = 2;
	////	if (groundY > LEVEL_H - 3)groundY = LEVEL_H - 3;
	////	fillColumn(&lvl, i, groundY, lvl.seaLvl);
	////	//std::cout << generateHeightAt(i) << std::endl;
	////}
	///*for (int i = 1; i < LEVEL_W; i++)
	//{
	//	if (heights[i] > heights[i - 1] + 1)heights[i] = heights[i - 1] + 1;
	//	if (heights[i] < heights[i - 1] - 1)heights[i] = heights[i - 1] - 1;

	//}
	//for (int i = LEVEL_W - 2; i >= 0; i--)
	//{
	//	if (heights[i] > heights[i + 1] + 1)heights[i] = heights[i + 1] + 1;
	//	if (heights[i] < heights[i + 1] - 1)heights[i] = heights[i + 1] - 1;
	//}*/

	//for (int i = 0; i< 2; i++)
	//{
	//	int temp[LEVEL_W];
	//	temp[0] = heights[0];
	//	temp[LEVEL_W - 1] = heights[LEVEL_W - 1];
	//	for (int j = 2; j < LEVEL_W-2; j++)
	//	{
	//		temp[j] = (heights[j-2]+heights[j - 1] + heights[j] + heights[j + 1]+heights[j+2]) / 5.0f;

	//	}
	//	for (int j = 0; j < LEVEL_W; j++)
	//	{
	//		heights[i] = temp[j];
	//	}
	//}
	//for (int i = 0; i < LEVEL_W; i++)
	//{
	//	fillColumn(&lvl, i, heights[i], lvl.seaLvl);
	//}

	float heights[LEVEL_W];
	for (int i = 0; i < LEVEL_W; i++)
	{
		heights[i] = fractalHeight((float)i);
		if (heights[i] < 2)heights[i] = 2;
		if (heights[i] > LEVEL_H - 3)heights[i] = LEVEL_H - 3;

	}
	/*for (int i = 1; i < LEVEL_W; i++)
	{
		float d = heights[i] - heights[i - 1];
		if (d > MAX_SLOPE)heights[i] = heights[i - 1] + MAX_SLOPE;
		if (d < -MAX_SLOPE)heights[i] = heights[i - 1] - MAX_SLOPE;
	}*/
	float* temp = new float[LEVEL_W];
	for (int pass = 0; pass < 2; pass++)
	{
		temp[0] = heights[0];
		temp[LEVEL_W - 1] = heights[LEVEL_W - 1];
		for (int j = 1; j < LEVEL_W - 1; j++)
		{
			temp[j] = (heights[j - 1] + heights[j]*2.0f  + heights[j + 1]) / 4.0f;
		}
		for (int i = 0; i < LEVEL_W; i++)
		{
			heights[i] = temp[i];
		}
	}
	delete[]temp;
	for (int i = 0; i < LEVEL_W; i++)
	{
		lvl.terrainHeight[i] = heights[i] * BLOCK_SIZE;
	}
	for (int i = 0; i < LEVEL_W; i++)
	{
		int groundY = (int)heights[i];
		fillColumn(&lvl, i, groundY, lvl.seaLvl);
	}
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
	case 1:
		lvl.infantryBatches = 3;
		lvl.aerialBatches = 2;
		lvl.undeadBatches = 3;
		lvl.alienBatches = 2;
		lvl.taraBatches = 3;
		lvl.bradleyCount = 2;
		lvl.subCount = 1;
		lvl.powPerBiome = 2;
		lvl.isBossLvl = false;
		break;
	case 2:
		lvl.infantryBatches = 3;
		lvl.aerialBatches = 3;
		lvl.undeadBatches = 4;
		lvl.alienBatches = 3;
		lvl.taraBatches = 3;
		lvl.bradleyCount = 2;
		lvl.subCount = 2;
		lvl.powPerBiome = 2;
		lvl.isBossLvl = false;
		break;
	case 3:
		lvl.infantryBatches = 0;

		lvl.isBossLvl = true;
		break;
	}
	currentLvl = &lvl;
	currentLvlIdx = indx;
	return true;
}

void LevelManager::unloadLvl()
{
	if (currentLvl)
	{
		currentLvl->freeMap();
		currentLvl = nullptr;
		currentLvlIdx = -1;
	}
}

void LevelManager::fillColumn(Level* lvl, int col, int groundY, int seaY)
{
	for (int i = 0; i < lvl->height - 1; i++)
	{
		char b = BLOCK_AIR;
		if (i >= groundY)
			b = BLOCK_SOLID;
		if (lvl->getBiomeAt(col) == BIOME_AQUATIC && i >= seaY && i < groundY)
			b = BLOCK_WATER;
		lvl->map[i][col] = b;
	}
}


void LevelManager::update(float t)
{
	if (raining)handleRain(t);
	else
	{
		rainTimer -= t;
		if (rainTimer <= 0.0f)triggerRain();
	}
}

float LevelManager::fractalHeight(float x)
{
	if (!noise || !profile)return (float)(LEVEL_H / 2);
	return profile->getHeight(*noise, x);
}

int LevelManager::generateHeightAt(int col)
{
	int r = (int)fractalHeight((float)col);
	if (r < 2)r = 2;
	if (r > LEVEL_H - 3)r = LEVEL_H - 3;
	return r;
}

float LevelManager::getGroundHeight(float wx)
{
	if (!currentLvl)return 0;
	int left = (int)(wx / BLOCK_SIZE);
	int right = left + 1;
	if (left < 0)left = 0;
	if (right >= currentLvl->width)right = currentLvl->width - 1;
	float t = (wx - left * BLOCK_SIZE) / BLOCK_SIZE;
	float h1 = currentLvl->terrainHeight[left];
	float h2 = currentLvl->terrainHeight[right];
	return h1 + (h2 - h1) * t;
}

void LevelManager::scrollCamera(int x, int y)
{
	cameraX += x;
	cameraY += y;
	if (cameraX < 0)cameraX = 0;
	if (cameraY < 0)cameraY = 0;
	if (currentLvl)
	{
		if (cameraX > currentLvl->width * BLOCK_SIZE - SCREEN_W)
			cameraX = currentLvl->width * BLOCK_SIZE - SCREEN_W;
		if (cameraY > currentLvl->height * BLOCK_SIZE - SCREEN_H)
			cameraY = currentLvl->height * BLOCK_SIZE - SCREEN_H;
	}
}

void LevelManager::generateCompaignPart(int px)
{
	if (!currentLvl)return;
	int start = px * CHUNK_W;
	int end = start + CHUNK_W;
	for (int i = start; i < end && i < currentLvl->width; i++)
	{
		fillColumn(currentLvl, i, generateHeightAt(i), currentLvl->seaLvl);
	}
}

void LevelManager::render()
{
	if (!currentLvl)return;
	/*int camCenCol = (cameraX + SCREEN_W / 2) / BLOCK_SIZE;
	int biome = currentLvl->getBiomeAt(camCenCol);
	if (biome == BIOME_AERIAL) Renderer::drawBackground(TEX_BG_SKY);
	else if (biome == BIOME_PLAINS)Renderer::drawBackground(TEX_BG_PLAINS);
	else Renderer::drawBackground(TEX_BG_OCEANS);*/

	int startCol = cameraX / BLOCK_SIZE;
	int startRow = cameraY / BLOCK_SIZE;
	int endRow = startRow + (SCREEN_H / BLOCK_SIZE) + 2;
	int endCol = startCol + (SCREEN_W / BLOCK_SIZE) + 2;
	if (startCol < 0)startCol = 0;
	if (startRow < 0)startRow = 0;
	if (endCol >= currentLvl->width)endCol = currentLvl->width - 1;
	if (endRow >= currentLvl->height)endRow = currentLvl->height - 1;

	for (int i = startCol; i < endCol; i++)
	{
		for (int j = startRow; j < endRow; j++)
		{
			char block = currentLvl->getBlock(i, j);
			if (block == BLOCK_AIR)continue;
			int sX = i * BLOCK_SIZE - cameraX;
			int sY = j * BLOCK_SIZE - cameraY;


			int texture;
			if (block == BLOCK_SOLID)texture = TEX_SOLID;
			else if (block == BLOCK_WATER)texture = TEX_WATER;
			else if (block == BLOCK_INDESTRUCTIBLE)texture = TEX_INDESTRUCTIBLE;
			else texture = TEX_SOLID;

			Renderer::drawTile(texture, sX, sY);

		}

	}
	if (raining)
	{
		Renderer::drawRainOverlay();
	}
}

int LevelManager::getBiomeAt(int x)const
{
	if (!currentLvl)return BIOME_PLAINS;
	return currentLvl->getBiomeAt(x/BLOCK_SIZE);
}

int LevelManager::getBiomeAt(int x, int y)
{
	return getBiomeAt(x);
}

bool LevelManager::isDestructible(int col, int row)const
{
	if (!currentLvl)return false;
	char c = currentLvl->getBlock(col, row);
	return c == BLOCK_SOLID || c == BLOCK_WATER;
}

bool LevelManager::isDestructible(int x, int y)
{
	return isDestructible(x / BLOCK_SIZE, y / BLOCK_SIZE);
}

void LevelManager::destroyBlocks(int x, int y, int r)
{
	if (!currentLvl)return;
	for (int i = y - r; i < y + r; i++)
	{
		for (int j = x - r; j < x + r; j++)
		{
			int dx = i - x;
			int dy = j - y;
			if (dx * dx + dy * dy > r * r || !isDestructible(i, j))continue;
			currentLvl->setBlock(i, j, BLOCK_AIR);
		}
	}
	if (r * 2 <= 3)recordCrater(x - r, y, r * 2, 1);
}

bool LevelManager::isCampaignDone()const
{
	return false;
}

void LevelManager::applyPerlinNoise(PerlinNoiseProfile* p)
{
	delete profile;
	profile = p;
}

void LevelManager::triggerRain()
{
	rainDur = 10 + (float)(rand() % 30);
	raining = true;
	rainTimer = 0;

}

void LevelManager::stopRain()
{
	rainTimer = 30 + (float)(rand() % 90);
	raining = false;

}

void LevelManager::handleRain(float t)
{
	rainTimer += t;
	if (rainTimer >= rainDur) {
		stopRain();
		return;
	}
	for (int i = 0; i < craterCount; i++)
		fillCrater(i, t);
}

void LevelManager::recordCrater(int x, int y, int w, int d)
{
	if (craterCount >= MAX_CRATERS || w > 3 || d < 1)return;
	
	
	
	Crater& c = craters[craterCount++];
	c.x = x; c.y = y; c.width = w; c.depth = d;
	c.exposedTimer = 0;
	c.filled = false;

}

void LevelManager::fillCrater(int indx, float t)
{
	Crater& c = craters[indx];;
	if (c.filled)return;
	c.exposedTimer += t;
	if (c.exposedTimer > 5 && currentLvl)
	{
		for (int i = c.x; i < c.x+c.width; i++)
		{
			for (int j = c.y; j <c.y+ c.depth; j++)
			{
				if (currentLvl->getBlock(i, j) == BLOCK_AIR)
					currentLvl->setBlock(i, j, BLOCK_WATER);
			}
			c.filled = true;
		}
	}
}

