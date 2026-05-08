#pragma once

const int SCREEN_W = 1280;
const int SCREEN_H = 720;
const int BLOCK_SIZE = 16;
const float MAX_SLOPE = 0.35f;
const int MAX_STEP = BLOCK_SIZE + 2;
const float MAX_FALL = 600;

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
const int CHUNK_W = 64;

const int SURVIVAL = 0;
const int CAMPAIGN = 1;

const int BASE_HP = 100;

const int TEX_SOLID = 0;
const int TEX_WATER = 1;
const int TEX_INDESTRUCTIBLE = 2;
const int TEX_BG_SKY = 3;
const int TEX_BG_PLAINS = 4;
const int TEX_BG_OCEANS = 5;
const int TEX_BAR_GREEN = 6;
const int TEX_BAR_DARK = 7;
const int TEX_DMG_LIGHT = 8;
const int TEX_DMG_HEAVY = 9;
const int TEX_RAIN_OVERLAY = 10;
const int TEX_METAL_SLUG = 11;
const int TEX_SLUG_FLYER = 12;
const int TEX_SLUG_MARINER = 13;
const int TEX_FLYING_TARA = 14;
const int TEX_BRADLEY = 15;
const int TEX_ENEMY_SUB = 16;
const int TEX_EXPLOSION = 17;
const int TEX_RENDERER_COUNT = 18;

const double PI = 3.14159565358979;
const double TWO_PI = 2 * PI;

const int METAL_SLUG = 0;
const int SLUG_FLYER = 1;
const int SLUG_MARINER = 2;
const int AMBIGUOUS = 3;

const int ENEMY_TARA = 0;
const int ENEMY_BRADLEY = 1;
const int ENEMY_SUB = 2;

const int MISSILE_HORIZONTAL = 0;
const int MISSILE_VERTICAL = 1;
const int MISSILE_REVERSE = 2;

const int STATE_GROUND = 0;
const int STATE_AIR = 1;
const int STATE_WATER = 2;

const int METAL_SLUG_HP = 3;
const int SLUG_FLYER_HP = 3;
const int SLUG_MARINER_HP = 4;
const int ENEMY_SUB_HP = 7;
const int BRADLEY_HP = 7;

