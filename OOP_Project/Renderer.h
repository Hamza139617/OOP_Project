#pragma once

#include<SFML/Graphics.hpp>
#include"Constants.h"


class Renderer
{
	static bool load(int id, const char* path);

public:
	static sf::Texture textures[TEX_RENDERER_COUNT];

	static bool init(sf::RenderWindow* win, const char* assetF, const char* fontF);
	static void drawRect(int x, int y, int w, int h, sf::Color col);
	static void clear(sf::Color col);
	static void display();
	static void appendTile(sf::VertexArray& batch, int tex, int x, int y, sf::Color tint=sf::Color::White);
	static void drawTiles(const sf::VertexArray& batch, int tex);
	static void drawBackground(int tex);
	static void drawSprite(int tex, int wX, int wY, int camX, int camY, bool flipX = false);
	static void drawHPBar(int sx, int sy, int hp, int maxHp, int barW, int barH);
	static void drawDamageOverlay(int dmgS);
	static void drawRainOverlay();
	static void makePath(char* dest, const char* file,const char*assetF);
	static sf::RenderWindow* window;
	static sf::Font font;
};