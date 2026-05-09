#pragma once

const int SCREEN_W = 1280;
const int SCREEN_H = 720;
const int BLOCK_SIZE = 16;
const float MAX_SLOPE = 0.35f;
const int MAX_STEP = BLOCK_SIZE + 2;
const float MAX_FALL = 600;

const int MAX_BULLETS = 24;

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
const int TEX_SLUG_MARINER = 11;
const int TEX_FLYING_TARA_IDLE = 12;
const int TEX_FLYING_TARA_UP = 13;
const int TEX_FLYING_TARA_DOWN = 14;
const int TEX_BRADLEY_IDLE = 15;
const int TEX_ENEMY_SUB_IDLE = 16;
const int TEX_METAL_SLUG_IDLE = 17;
const int TEX_METAL_SLUG_FORWARD = 18;
const int TEX_METAL_SLUG_BACKWARD = 19;
const int TEX_METAL_SLUG_ENTERING_EXITING = 20;
const int TEX_METAL_SLUG_SHOOTUP = 21;
const int TEX_METAL_SLUG_SHOOTDOWN = 22;
const int TEX_METAL_SLUG_SHOOTLEFT = 23;
const int TEX_METAL_SLUG_SHOOTRIGHT = 24;
const int TEX_METAL_SLUG_BULLETUPDOWN = 25;
const int TEX_METAL_SLUG_BULLETLEFTRIGHT = 26;
const int TEX_SLUG_FLYER_IDLE = 27;
const int TEX_SLUG_MARINER_IDLE = 28;
const int TEX_EXPLOSION = 29;
const int TEX_ENEMY_SUB = 30;
const int TEX_METAL_SLUG = 31;
const int TEX_SLUG_FLYER = 32;
const int TEX_RENDERER_COUNT = 33;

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

//const int BULLET_TYPE = 99;

const int IDLE = 0;
const int FORWARD = 1;
const int BACKWARD = 2;
const int ENTER_EXIT = 3;
const int SHOOT_UP = 4;
const int SHOOT_DOWN = 5;
const int SHOOT_LEFT = 6;
const int SHOOT_RIGHT = 7;
const int ANIMATION_COUNT = 8;

const int LIVE_BUF_CAP = 44100 * 3;
const int COMBO_MAX_PRESSES = 8;
const int HISTORY_MAX = 20;
const int HISTORY_ENTRY_LEN = 256;

const int TOKEN_KEYWORD = 0;
const int TOKEN_FIELD = 1;
const int TOKEN_NUMBER = 2;
const int TOKEN_COMMA = 3;
const int TOKEN_UNKNOWN = 4;
const int TOKEN_END = 5;

const int ADD = 0;
const int SUBTRACT = 1;
const int SET = 2;
const int PRINT = 3;
const int UNKNOWN = -1;

const int MAX_FIELDS = 16;
const int MAX_OUTPUT = 512;

const char* JAMA = "JAMA";
const char* NIKALO = "NIKALO";
const char* RAKH = "RAKH";
const char* DIKHA = "DIKHA";

const char* LIVES = "LIVES";
const char* AMMO = "AMMO";
const char* GRENADES = "GRENADES";
const char* HEALTH = "HEALTH";
const char* SCORE = "SCORE";

const int INPUT_MAX = 256;
const int DISPLAY_MAX = 512;
const int OUTPUT_LINES = 18;
const int LINE_BUF_LEN = 80;

const float CHAR_W = 8.4f;
const int PROMPT_LEN = 3;