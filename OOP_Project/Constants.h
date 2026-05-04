#pragma once

const int SCREEN_W = 1280;
const int SCREEN_H = 720;
const int BLOCK_SIZE = 16;

const int BLOCK_AIR = 0;
const int BLOCK_SOLID = 1;
const int BLOCK_WATER = 2;
const int BLOCK_INDESTRUCTIBLE = 3;

const int BIOME_AERIAL = 0;
const int BIOME_PLAINS = 1;
const int BIOME_AQUATIC = 2;

const int HEALTHY = 0;
const int INJURED = 1;
const int CRITICAL = 2;
const int DEAD = 3;

const float DAMAGE_WINDOW = 1;
const int AMPLIFIED = 0;
const int FLAT = 1;
const int NORMAL = 2;

const float GRAVITY = 800.0f;
const float JUMP_FORCE = -500.0f;

const float RAIN_MIN_INT = 30;
const float RAIN_MAX_INT = 120;
const float RAIN_MIN_DUR = 10;
const float RAIN_MAX_DUR = 40;
const float CRATER_FILL_TIME = 5;

const int LEVEL_W = 200;
const int LEVEL_H = 48;
const int MAX_LEVELS = 4;
const int MAX_CRATERS = 64;
const int PART_X = 64;

const int SURVIVAL = 0;
const int CAMPAIGN = 1;

const int BASE_HP = 100;

const int CHUNK_W = 64;