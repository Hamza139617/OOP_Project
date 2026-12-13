#pragma once

#include "Entity.h"

class InteractableObject : public Entity
{
public:
	void render(int camX, int camY) override;

protected:
	sf::Texture objectTexture;
	sf::Sprite objectSprite;
};

class Pow : public InteractableObject
{
    friend class MissionArchive;
public:
	Pow();
	void release();
	void render(int camX, int camY) override;
	bool& getIsFree() override { return freed; }
	void update(float dt) override;

private:
	sf::Texture runTexture;
	bool freed = false;
	float animationTime = 0;
	std::size_t frameIndex = 0;
};

class Supply : public InteractableObject
{
    friend class MissionArchive;
public:
	Supply(int x, int y);
	Supply(int x, int y, int roll);
	~Supply() override;
	void update(float dt) override;
	Firearm* getFireArm() override;

private:
	Firearm* firearm = nullptr;
};
