#include"Renderer.h"
#include<cstdio>
#include<iostream>
sf::RenderWindow* Renderer::window = nullptr;
sf::Font Renderer::font;
sf::Texture Renderer::textures[TEX_RENDERER_COUNT];

bool Renderer::load(int id,const char*path)
{
	if (!textures[id].loadFromFile(path)) {
		std::cerr << "Could not load texture " << path << '\n';
		return false;
	}
	textures[id].setSmooth(true);
	textures[id].generateMipmap();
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
	makePath(path, "blocks/deepslate_top.png", assetF);
	ok &= load(TEX_SOLID, path);
	makePath(path, "blocks/stone.png", assetF);
	ok &= load(TEX_INDESTRUCTIBLE, path);
    makePath(path,"blocks/dirt.png",assetF);ok &= load(TEX_SOIL,path);
    makePath(path,"blocks/grass_block_side.png",assetF);ok &= load(TEX_GRASS,path);
    makePath(path,"blocks/andesite.png",assetF);ok &= load(TEX_ROCK,path);

	
	

	return font.loadFromFile(fontF) && ok;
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

void Renderer::appendTile(sf::VertexArray& batch, int tex, int sx, int sy,sf::Color tint)
{
	const auto size = textures[tex].getSize();
	const sf::Color color = tex == TEX_WATER ? sf::Color(29, 112, 156, 138) : tint;
	const float x = static_cast<float>(sx);
	const float y = static_cast<float>(sy);
	const float w = static_cast<float>(size.x);
	const float h = static_cast<float>(size.y);
	batch.append(sf::Vertex({x, y}, color, {0, 0}));
	batch.append(sf::Vertex({x + BLOCK_SIZE, y}, color, {w, 0}));
	batch.append(sf::Vertex({x + BLOCK_SIZE, y + BLOCK_SIZE}, color, {w, h}));
	batch.append(sf::Vertex({x, y + BLOCK_SIZE}, color, {0, h}));
}

void Renderer::drawTiles(const sf::VertexArray& batch, int tex)
{
	if (!window || batch.getVertexCount() == 0) return;
	sf::RenderStates state;
	if (tex != TEX_WATER) state.texture = &textures[tex];
	window->draw(batch, state);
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

void Renderer::drawRect(int x,int y,int width,int height,sf::Color color)
{
    if(!window)return;
    sf::RectangleShape shape({float(width),float(height)});
    shape.setPosition(float(x),float(y));shape.setFillColor(color);window->draw(shape);
}

void Renderer::drawDamageOverlay(int stage)
{
    if(stage>0)drawRect(0,0,SCREEN_W,SCREEN_H,sf::Color(190,0,18,stage==INJURED?44:88));
}

void Renderer::drawRainOverlay() {

	if (!window) return;

	sf::RectangleShape overlay({float(SCREEN_W), float(SCREEN_H)});
	overlay.setFillColor(sf::Color(78, 108, 141, 32));
	window->draw(overlay);
}
