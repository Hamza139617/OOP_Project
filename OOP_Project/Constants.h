#pragma once
#include <SFML/Graphics.hpp>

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
const int TEX_SOIL = 11;
const int TEX_GRASS = 12;
const int TEX_ROCK = 13;
const int TEX_RENDERER_COUNT = 33;

const double PI = 3.14159565358979;
const double TWO_PI = 2 * PI;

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

extern const char* const JAMA;
extern const char* const NIKALO;
extern const char* const RAKH;
extern const char* const DIKHA;

extern const char* const LIVES;
extern const char* const AMMO;
extern const char* const GRENADES;
extern const char* const HEALTH;
extern const char* const SCORE;

const int INPUT_MAX = 256;
const int DISPLAY_MAX = 512;
const int OUTPUT_LINES = 18;
const int LINE_BUF_LEN = 80;

const float CHAR_W = 8.4f;
const int PROMPT_LEN = 3;

const int TEX_BULLET = 0;
const int TEX_ROCKET = 1;
const int TEX_FLAME = 2;
const int TEX_LASER = 3;
const int TEX_GRENADE = 4;
const int TEX_EXPLOSION = 5;
const int TEX_FIREPOOL = 6;
const int TEX_SMOKE = 7;

const int VC_FFT_SIZE = 2048;
const int VC_SAMPLE_RATE = 44100;
const int VC_MIC_BUFS = 2;
const int VC_MIC_BUFS_FRAMES = VC_FFT_SIZE * 4;
const float VC_THRESHOLD = 0.40f;
const int VC_LIVE_CAPACITY = VC_SAMPLE_RATE * 5;
const double VC_PI = 3.14159265358979323846;

const int NUM_BUFS = 2;
const int FRAMES_EACH = 4096;

const sf::Color GOLD = sf::Color(255, 215, 0, 255);
const sf::Color SILVER = sf::Color(192, 192, 192, 255);
const sf::Color BRONZE = sf::Color(205, 127, 50, 255);
const sf::Color COL_NORMAL = sf::Color(220, 220, 220, 255);
const sf::Color HEADER = sf::Color(255, 165, 0, 255); // orange
const sf::Color BG_TITLE = sf::Color(255, 255, 50, 255); // yellow
const sf::Color FLAWLESS = sf::Color(100, 255, 150, 255); // bright green

const int MAX_ENTRIES = 10;
 const int ENTRIES_PER_PAGE = 5;
 const int FILE_PATH_CAP = 256;
 const int COL_COUNT = 6;