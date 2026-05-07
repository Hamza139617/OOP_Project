#include"Renderer.h"
#include<cstdio>
#include<iostream>
sf::RenderWindow* Renderer::window = nullptr;
sf::Font Renderer::font;
sf::Texture Renderer::textures[TEX_RENDERER_COUNT];

bool Renderer::load(int id,const char*path)
{
	sf::Texture solid;
	if (!textures[id].loadFromFile(path)) {
		std::cout << "Couldn't load solid tex";
		return false;
	}
	return true;
}

void concat(const char* a, const char* b, char* dest, unsigned int size) {
	if (size == 0) return;
	unsigned int i = 0;

	while (a[i] && i < size - 1) {
		dest[i] = a[i];
		i++;
	}

	unsigned int j = 0;

	while (b[j] && i < size - 1) {
		dest[i++] = b[j++];
	}

	dest[i] = '\0';
}

void Renderer::makePath(char* dest, const char* file, const char*assetF)
{
	concat(assetF, file, dest, 255);
}
bool Renderer::init(sf::RenderWindow* win, const char* assetF, const char* fontF)
{
	window = win;
	char path[256];
	bool ok = true;
	makePath(path, "grass_block_side.png", assetF);
	ok &= load(TEX_SOLID, path);
	makePath(path, "source_water.png", assetF);
	ok &= load(TEX_WATER, path);
	makePath(path, "deepslatde_top.png",assetF);
	ok &= load(TEX_INDESTRUCTIBLE, path);
////	makePath(path, "source_bgsky.png", assetF);
//	ok &= load(TEX_BG_SKY, path);
////	makePath(path, "deepslate_top.png", assetF);
//	ok &= load(TEX_BG_PLAINS, path);
////	makePath(path, "bgoceqans.png", assetF);
//	ok &= load(TEX_BG_OCEANS, path);

	// others remaining

	if (!font.loadFromFile(fontF))
		std::cout << "Counldn't load font";
	
	return true;
}

void Renderer::clear(sf::Color col)
{
	if (window)
		window->clear(col);
}

void Renderer::display()
{
	if (window)
		window->display();
}

void Renderer::drawTile(int id, int sx, int sy)
{
	if (!window)return;
	if (id < 0 || id >= TEX_RENDERER_COUNT)return;

	if (sx + BLOCK_SIZE<0 || sx>SCREEN_W)return;
	if (sy + BLOCK_SIZE<0 || sy>SCREEN_H)return;

	sf::Sprite sp;
	sp.setTexture(textures[id]);
	sp.setPosition(sx, sy);
	window->draw(sp);
}

void Renderer::drawBackground(int textId) {
	if (!window || textId < 0 || textId >= TEX_RENDERER_COUNT) return;

	sf::Vector2u sz = textures[textId].getSize();

	if (sz.x == 0 || sz.y == 0) return;

	float scaleX = (float)SCREEN_W / (float)sz.x;
	float scaleY = (float)SCREEN_H / (float)sz.y;

sf::Sprite sp;
sp.setTexture(textures[textId]);
sp.setScale(scaleX, scaleY);
sp.setPosition(0.0f, 0.0f);
window->draw(sp);


}

void Renderer::drawSprite(int id, int wx, int wy, int camX, int camY, bool flipX)
{
	if (!window || id < 0 || id >= TEX_RENDERER_COUNT)return;
	int sx = wx - camX;
	int sy = wy - camY;

	sf::Vector2u sz = textures[id].getSize();

	if (sx + (int)sz.x<0 || sx>SCREEN_W)return;
	if (sy + (int)sz.y<0 || sy>SCREEN_H)return;

	sf::Sprite sp;
	sp.setTexture(textures[id]);
	if (flipX)
	{
		sp.setScale(-1, 1);
		sp.setPosition(sx+sz.x, sy);
	}
	else
	{
		sp.setScale(1, 1)
			;
		sp.setPosition(sx, sy);

	}
	window->draw(sp);
}

//text to be

void Renderer::drawDamageOverlay(int dmgS)
{
	if (!window || dmgS <= 0)return;
	int id = dmgS == 1 ? TEX_DMG_LIGHT : TEX_DMG_HEAVY;
	sf::Sprite sp;
	sp.setTexture(textures[id]);
	sp.setScale((float)SCREEN_W, (float)SCREEN_H);
	sp.setPosition(0, 0);
	window->draw(sp);

}

void Renderer::drawRainOverlay() {

	if (!window) return;

	sf::Sprite ov;
	ov.setTexture(textures[TEX_RAIN_OVERLAY]);
	ov.setScale((float)SCREEN_W, (float)SCREEN_H);
	ov.setPosition(0.0f, 0.0f);
	window->draw(ov);

}