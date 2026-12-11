#include <climits>
#include <algorithm>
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

int Level::groundRow(int col) const
{
    if (!generator) return int(terrainHeight[std::clamp(col,0,width-1)] / BLOCK_SIZE);
    const int slot = (col % width + width) % width;
    if (cachedCols[slot] != col) {
        terrainHeight[slot] = float(generator->campaignRow(col) * BLOCK_SIZE);
        cachedCols[slot] = col;
    }
    return int(terrainHeight[slot]/BLOCK_SIZE);
}

char Level::getBlock(int col, int row)const
{
	if (row < 0 || row >= height) return BLOCK_AIR;
    if (generator) {
        if (row == height-1) return BLOCK_INDESTRUCTIBLE;
        if (auto it=edits.find({col,row}); it!=edits.end()) return it->second;
        const int ground=groundRow(col);
        return row >= ground ? BLOCK_SOLID : row >= seaLvl ? BLOCK_WATER : BLOCK_AIR;
    }
    if (col < 0 || col >= width) return BLOCK_AIR;
	return map[row][col];
}

int Level::getBiomeAt(int col)const
{
	if (generator) { const int h=groundRow(col); return h >= seaLvl+1 ? BIOME_AQUATIC : h < 24 ? BIOME_AERIAL : BIOME_PLAINS; }
    if (isBossLvl) return col < width/4 ? BIOME_PLAINS : col < width/2 ? BIOME_AERIAL : col < 3*width/4 || col%24<12 ? BIOME_AQUATIC : BIOME_PLAINS;
    if (col < aerialEnd)return BIOME_AERIAL;
	if (col < plainsEnd)return BIOME_PLAINS;
	return BIOME_AQUATIC;
}

int Level::reinforcementX(int planned, int player) const
{
    constexpr int clearance=320;
    const int limit=std::max(0,width*BLOCK_SIZE-180);
    if (!generator) planned=std::clamp(planned,0,limit);
    if (std::abs(planned-player)>=clearance) return planned;
    const int side=planned < player ? -1 : 1;
    int candidate=player+side*clearance;
    if (!generator) {
        if (candidate<0 || candidate>limit) candidate=player-side*clearance;
        candidate=std::clamp(candidate,0,limit);
    }
    return candidate;
}

void Level::setBlock(int col, int row, char val)
{
	if (row == height-1) return;
    if (generator) { if (row >= 0 && row < height) edits[{col,row}]=val; return; }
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
	std::minstd_rand permutation(seed);
	for (int i = 0; i < 256; i++)
	{
		p[i] = i;
	}
	for (int i = 255; i > 0; i--)
	{
		int j = int(permutation() % (i + 1));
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
cameraX(0), cameraY(0), noise(nullptr), profile(nullptr), raining(false), rainTimer(60), rainDur(0), scrollX(0), scrollY(0), screenX(0), screenY(0)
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

void LevelManager::init(int mode, int seed, unsigned weatherSeed)
{
	gameMode = mode;
    weather.seed(weatherSeed ? weatherSeed : static_cast<unsigned>(seed));
    rainTimer=float(30+weather()%91);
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
    lvl.isBossLvl = indx == MAX_LEVELS-1;
    lvl.generator = gameMode == CAMPAIGN && !lvl.isBossLvl ? this : nullptr;
    lvl.edits.clear();
    lvl.cachedCols.fill(INT_MIN);
    craters.clear();
    for (int col=0; col<lvl.width; ++col) {
        const int biome=lvl.getBiomeAt(col);
        const float variation = (fractalHeight(float(col+indx*67)) - 34.f);
        int h;
        if (lvl.isBossLvl) h = biome==BIOME_PLAINS ? 30 : biome==BIOME_AERIAL ? 20 : 45;
        else if (biome==BIOME_AERIAL) h=int(21 + 4*std::sin(col*.15) + variation);
        else if (biome==BIOME_PLAINS) h=int(31 + 2*std::sin(col*.09) + variation*.35f);
        else h=int(44 + std::sin(col*.11));
        if (col>0 && !lvl.generator) {
            const int previous=int(lvl.terrainHeight[col-1]/BLOCK_SIZE);
            h=std::clamp(h,previous-1,previous+1);
        }
        lvl.terrainHeight[col]=float(h*BLOCK_SIZE);
        fillColumn(&lvl,col,h,lvl.seaLvl);
    }
    lvl.cachedCols.fill(INT_MIN);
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
	lvl->map[lvl->height - 1][col] = BLOCK_INDESTRUCTIBLE;
}


void LevelManager::update(float t)
{
	sceneTime+=t;
    while (t > 0) {
        float remaining = raining ? rainDur - rainTimer : rainTimer;
        float step = std::min(t, std::max(0.f, remaining));
        if (raining) handleRain(step);
        else rainTimer -= step;
        t -= step;
        if (step >= remaining) {
            if (raining) stopRain(); else triggerRain();
        }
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

float LevelManager::getGroundHeight(float worldX)
{
    if(!currentLvl)return 0;
    int col=int(std::floor(worldX/BLOCK_SIZE));
    if(!currentLvl->generator)col=std::clamp(col,0,currentLvl->width-1);
    for(int row=0;row<currentLvl->height;++row){
        char tile=currentLvl->getBlock(col,row);
        if(tile==BLOCK_SOLID || tile==BLOCK_INDESTRUCTIBLE)return float(row*BLOCK_SIZE);
    }
    return float(currentLvl->height*BLOCK_SIZE);
}

void LevelManager::scrollCamera(int x, int y)
{
	cameraX += x;
	cameraY += y;
	if (cameraX < 0 && (!currentLvl || !currentLvl->generator))cameraX = 0;
	if (cameraY < 0)cameraY = 0;
	if (currentLvl)
	{
		if (!currentLvl->generator && cameraX > currentLvl->width * BLOCK_SIZE - SCREEN_W)
			cameraX = currentLvl->width * BLOCK_SIZE - SCREEN_W;
		if (cameraY > currentLvl->height * BLOCK_SIZE - SCREEN_H)
			cameraY = currentLvl->height * BLOCK_SIZE - SCREEN_H;
	}
}

void LevelManager::generateCompaignPart(int chunk)
{
    if (!currentLvl || !currentLvl->generator) return;
    const long long start = static_cast<long long>(chunk) * CHUNK_W;
    for (long long col = std::max<long long>(INT_MIN, start);
         col < start + CHUNK_W && col <= INT_MAX; ++col)
        currentLvl->groundRow(static_cast<int>(col));
}

void LevelManager::render()
{
	if (!currentLvl) return;

	const int startCol = int(std::floor(double(cameraX)/BLOCK_SIZE));
	const int startRow = cameraY / BLOCK_SIZE;
	const int endCol = currentLvl->generator ? startCol + SCREEN_W/BLOCK_SIZE+2 : std::min(currentLvl->width, (cameraX + SCREEN_W + BLOCK_SIZE - 1) / BLOCK_SIZE);
	const int endRow = std::min(currentLvl->height, (cameraY + SCREEN_H + BLOCK_SIZE - 1) / BLOCK_SIZE);
	sf::VertexArray surface(sf::Quads);
    auto strip=[&](int x,int y,int w,int h,sf::Color c) {
        surface.append({{float(x),float(y)},c}); surface.append({{float(x+w),float(y)},c});
        surface.append({{float(x+w),float(y+h)},c});surface.append({{float(x),float(y+h)},c});
    };
    std::array<sf::VertexArray,TEX_ROCK+1> tiles;
    for(auto& batch:tiles)batch.setPrimitiveType(sf::Quads);
	for (int col = startCol; col < endCol; ++col)
	{
		for (int row = startRow; row < endRow; ++row)
		{
			const char block = currentLvl->getBlock(col, row);
			if (block == BLOCK_AIR) continue;
			const int biome=currentLvl->getBiomeAt(col);
            const int depth=std::max(0,row-currentLvl->groundRow(col));
            int tex=block==BLOCK_WATER?TEX_WATER:block==BLOCK_INDESTRUCTIBLE?TEX_INDESTRUCTIBLE:TEX_SOLID;
            if(block==BLOCK_SOLID && depth<5) {
                tex=biome==BIOME_PLAINS && depth==0?TEX_GRASS:biome==BIOME_AERIAL?TEX_ROCK:TEX_SOIL;
            }
            // The larger strata run across tile boundaries. Collision continues to use the voxel map.
            const unsigned grain=(unsigned(col)*2654435761u+unsigned(row)*131u)>>29;
            int shade=std::clamp(222-depth*6+int(grain)*2,124,242);
            const sf::Color tint=biome==BIOME_AQUATIC?sf::Color(shade*.68f,shade*.88f,shade):
                biome==BIOME_AERIAL?sf::Color(shade*.86f,shade*.91f,shade):sf::Color(shade,shade*.95f,shade*.83f);
			const int sx=col*BLOCK_SIZE-cameraX, sy=row*BLOCK_SIZE-cameraY;
            Renderer::appendTile(tiles[tex],tex,sx,sy,tint);
            if(block==BLOCK_SOLID && currentLvl->getBlock(col,row-1)!=BLOCK_SOLID){
                int biome=currentLvl->getBiomeAt(col);
                sf::Color edge=biome==BIOME_AQUATIC?sf::Color(132,145,117):biome==BIOME_PLAINS?sf::Color(143,155,92):sf::Color(153,151,133);
                strip(sx,sy,BLOCK_SIZE,2,edge);strip(sx,sy+2,BLOCK_SIZE,3,sf::Color(63,59,43,170));
                if (biome==BIOME_PLAINS && grain<4 && currentLvl->getBlock(col,row-1)==BLOCK_AIR) {
                    int stem=sx+int(grain)*3;
                    strip(stem,sy-3,2,3,sf::Color(104,128,75));
                    strip(stem+3,sy-2,2,2,sf::Color(161,166,95));
                }
            }else if(block==BLOCK_WATER && currentLvl->getBlock(col,row-1)==BLOCK_AIR){
                int wave=int(std::sin(col*.6f+sceneTime*2)*1.5f);
                strip(sx,sy+wave,BLOCK_SIZE,2,sf::Color(167,226,231,210));
                strip(sx+int(grain),sy+5,5,1,sf::Color(131,199,209,126));
            }else if(block==BLOCK_SOLID && depth>1 && grain==0 && (row+col)%5==0) {
                strip(sx+4,sy+7,7,1,sf::Color(195,171,133,98));
                strip(sx+10,sy+6,3,1,sf::Color(210,190,143,85));
            }
		}
	}
	for (int tex : {TEX_SOLID, TEX_SOIL,TEX_GRASS,TEX_ROCK,TEX_INDESTRUCTIBLE, TEX_WATER})
		Renderer::drawTiles(tiles[tex], tex);
	if(Renderer::window)Renderer::window->draw(surface);
    if (raining && Renderer::window) {
        Renderer::drawRainOverlay();
        sf::VertexArray rain(sf::Lines);
        std::array<int, SCREEN_W/BLOCK_SIZE+4> surfaces;
        const int first = int(std::floor(float(cameraX)/BLOCK_SIZE)) - 1;
        for (int i=0; i<int(surfaces.size()); ++i) {
            int row=0;
            while(row<currentLvl->height && currentLvl->getBlock(first+i,row)==BLOCK_AIR) ++row;
            surfaces[i]=row*BLOCK_SIZE-cameraY;
        }
        for(int i=0;i<135;++i) {
            float sx=std::fmod(i*197.f+sceneTime*123.f,SCREEN_W+20.f)-10;
            float sy=std::fmod(i*89.f+sceneTime*530.f,SCREEN_H+24.f)-12;
            int col=int(std::floor((sx+cameraX)/BLOCK_SIZE))-first;
            int surface=surfaces[std::clamp(col,0,int(surfaces.size())-1)];
            if (sy >= surface) continue;
            if (sy+16 >= surface) {
                rain.append({{sx-4.f,float(surface)-2},sf::Color(171,215,226,140)});
                rain.append({{sx+3.f,float(surface)},sf::Color(171,215,226,45)});
            }
            rain.append({{sx,sy},sf::Color(190,218,235,25)});rain.append({{sx-4,std::min(sy+16,float(surface))},sf::Color(180,212,233,110)});
        }
        Renderer::window->draw(rain);
    }
}

int LevelManager::getBiomeAt(int x)const
{
	if (!currentLvl)return BIOME_PLAINS;
	return currentLvl->getBiomeAt(int(std::floor(double(x)/BLOCK_SIZE)));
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
	return static_cast<const LevelManager&>(*this).isDestructible(int(std::floor(double(x)/BLOCK_SIZE)), int(std::floor(double(y)/BLOCK_SIZE)));
}

void LevelManager::destroyBlocks(int col, int row, int radius)
{
    if (!currentLvl || radius <= 0) return;
    int left=col+radius+1, right=col-radius-1, top=currentLvl->height,bottom=-1;
    for (int y=row-radius;y<=row+radius;++y) for (int x=col-radius;x<=col+radius;++x) {
        if ((x-col)*(x-col)+(y-row)*(y-row)>radius*radius) continue;
        const char tile=currentLvl->getBlock(x,y);
        if (tile!=BLOCK_SOLID && tile!=BLOCK_WATER) continue;
        currentLvl->setBlock(x,y,BLOCK_AIR);
        left=std::min(left,x); right=std::max(right,x); top=std::min(top,y); bottom=std::max(bottom,y);
    }
    if (bottom>=top) recordCrater(left,top,right-left+1,bottom-top+1);
}

int LevelManager::campaignRow(int col) const
{
    const double broad=noise->noise(col*.004,0.47,1.36);
    const float detail=profile->getHeight(*noise,float(col));
    return std::clamp(int(30 + 38*broad + (detail-32)*.7),7,LEVEL_H-3);
}

void LevelManager::applyPerlinNoise(PerlinNoiseProfile* p)
{
	delete profile;
	profile = p;
}

void LevelManager::triggerRain()
{
	rainDur = 10 + (float)(weather() % 31);
	raining = true;
	rainTimer = 0;

}

void LevelManager::stopRain()
{
	rainTimer = 30 + (float)(weather() % 91);
	raining = false;

}

void LevelManager::handleRain(float t)
{
    rainTimer += t;
    for (auto& c : craters) fillCrater(c,t);
    std::erase_if(craters, [](const Crater& c){ return c.filled; });
}

void LevelManager::recordCrater(int x, int y, int w, int d)
{
    int right = x + w, bottom = y + d;
    for (auto& old : craters) {
        if (old.filled || old.x > right || old.x + old.width < x ||
            old.y >= bottom || old.y + old.depth <= y) continue;
        right = std::max(right, old.x + old.width);
        bottom = std::max(bottom, old.y + old.depth);
        x = std::min(x, old.x); y = std::min(y, old.y);
        old.filled = true;
    }
    std::erase_if(craters, [](const Crater& c){return c.filled;});
    if (right - x <= 3 && bottom > y)
        craters.push_back({x,y,right-x,bottom-y,0.f,false});
}

void LevelManager::fillCrater(Crater& c, float dt)
{
    if (c.filled) return;
    auto solid = [](char tile){return tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE;};
    bool exposed = false;
    for (int col = c.x; col < c.x+c.width && !exposed; ++col) {
        int row=0;
        while(row<c.y && !solid(currentLvl->getBlock(col,row))) ++row;
        exposed = row==c.y && !solid(currentLvl->getBlock(col,c.y));
    }
    if (!exposed) return;
    c.exposedTimer += dt;
    if (c.exposedTimer < 5.f) return;
    const int layers = std::min(c.depth, 1 + int((c.exposedTimer - 5.f) / .65f));
    for (int row = c.y + c.depth - 1; row >= c.y + c.depth - layers; --row) {
        for (int col = c.x; col < c.x + c.width;) {
            if (currentLvl->getBlock(col,row) != BLOCK_AIR) { ++col; continue; }
            const int first = col;
            bool supported = true;
            while (col < c.x+c.width && currentLvl->getBlock(col,row) == BLOCK_AIR) {
                supported &= currentLvl->getBlock(col,row+1) != BLOCK_AIR;
                ++col;
            }
            if (supported && solid(currentLvl->getBlock(first-1,row)) && solid(currentLvl->getBlock(col,row)))
                for (int x = first; x < col; ++x) currentLvl->setBlock(x,row,BLOCK_WATER);
        }
    }
    c.filled = layers == c.depth;
}
