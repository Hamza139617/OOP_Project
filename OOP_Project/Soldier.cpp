#include "Soldier.h"
#include "Renderer.h"
#include "Weapon.h"
#include <algorithm>

namespace {
constexpr float MoveSpeed = 180.f;
constexpr float ShotSpeed = 1200.f;
constexpr float FireDuration = 0.08f;
constexpr float RunFrameDuration = 0.1f;
constexpr float KnifeFrameDuration = 0.2f;

bool pressed(sf::Keyboard::Key key, bool& wasDown)
{
	const bool down = sf::Keyboard::isKeyPressed(key);
	const bool justPressed = down && !wasDown;
	wasDown = down;
	return justPressed;
}

void setPose(sf::Sprite& sprite, const sf::Texture& texture, sf::IntRect frame,
	float displayHeight, bool right, float anchorX, float anchorY)
{
	sprite.setTexture(texture);
	sprite.setTextureRect(frame);
	const float scale = frame.height > 0 ? displayHeight / static_cast<float>(frame.height) : 1.f;
	sprite.setScale(right ? scale : -scale, scale);
	sprite.setOrigin(frame.width * anchorX, frame.height * anchorY);
}

sf::IntRect fullFrame(const sf::Texture& texture)
{
	const auto size = texture.getSize();
	return {0, 0, static_cast<int>(size.x), static_cast<int>(size.y)};
}
}

PlayerSoldier::PlayerSoldier(int character, int bodyHeight, int initialHealth, const char* body,
	const char* legs, const char* run, const char* fire, const char* knife, const char* machineGun,
	RunFrames running, KnifeFrames melee)
	: runFrames(running), knifeFrames(melee)
{
	type = character;
	setSize(32, bodyHeight);
	setHealth(initialHealth);
	idleTexture.loadFromFile(body);
	legsTexture.loadFromFile(legs);
	runTexture.loadFromFile(run);
	fireTexture.loadFromFile(fire);
	knifeTexture.loadFromFile(knife);
	machineGunTexture.loadFromFile(machineGun);
	bulletTexture.loadFromFile("Sprites/4x upscaled/bullet.png");
	bulletSprite.setTexture(bulletTexture);
	bulletSprite.setOrigin(0, bulletTexture.getSize().y / 2.f);
	updateAnimation(0);
}

PlayerSoldier::~PlayerSoldier()
{
	for (Firearm* weapon : weapons) delete weapon;
}

void PlayerSoldier::addWeapon(Firearm* weapon)
{
	if (!weapon) return;
	if (weaponCount == static_cast<int>(weapons.size()))
	{
		delete weapon;
		return;
	}
	weapons[weaponCount++] = weapon;
	heavyGun = heavyGun || weapon->getType();
}

void PlayerSoldier::nextWeapon()
{
	currentWeapon = weaponCount ? (currentWeapon + 1) % weaponCount : -1;
}

int PlayerSoldier::getAmmo() const
{
	return currentWeapon < 0 ? -1 : weapons[currentWeapon]->getAmmo();
}

int PlayerSoldier::getBulletWidth() const { return static_cast<int>(bulletTexture.getSize().x); }
int PlayerSoldier::getBulletHeight() const { return static_cast<int>(bulletTexture.getSize().y); }

void PlayerSoldier::finishVehicleExit()
{
	enterWasDown = true;
	enterRequested = false;
	setActive(true);
}

void PlayerSoldier::handleInput()
{
	const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
	const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
	applyControls(int(right) - int(left), pressed(sf::Keyboard::Up, jumpWasDown),
		pressed(sf::Keyboard::X, shotWasDown), pressed(sf::Keyboard::K, knifeWasDown),
		pressed(sf::Keyboard::E, enterWasDown));
}

void PlayerSoldier::applyControls(int movement, bool jump, bool shoot, bool melee, bool enter)
{
	velocityX = std::clamp(movement, -1, 1) * MoveSpeed;
	if (velocityX != 0) facingRight = velocityX > 0;
	if (jump && isOnGround()) velocityY = JUMP_FORCE;
	enterRequested = enter;
	if (melee) knifeTime = 0;
	if (shoot && !bulletShow)
	{
		bulletShow = true;
		bulletDirection = facingRight;
		bulletX = static_cast<float>(bulletDirection ? x + width : x - 1);
		bulletY = y + height * 0.4f;
		fireTime = FireDuration;
	}
}

void PlayerSoldier::update(float dt)
{
	applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	moveWithTerrain(dt, true);

	if (bulletShow)
		bulletShow = advanceShot(bulletX, bulletY, bulletDirection ? ShotSpeed : -ShotSpeed, dt, SCREEN_W);
	updateAnimation(dt);
}

void PlayerSoldier::updateAnimation(float dt)
{
	const float torsoHeight = height * 0.64f;
	const float legsHeight = height * 0.46f;
	fireTime = std::max(0.f, fireTime - dt);

	if (isOnGround() && velocityX != 0)
	{
		runTime += dt;
		if (runTime >= RunFrameDuration)
		{
			runTime -= RunFrameDuration;
			runFrame = (runFrame + 1) % static_cast<int>(runFrames.size());
		}
		setPose(legSprite, runTexture, runFrames[runFrame], legsHeight, facingRight, 0.5f, 1.f);
	}
	else
	{
		runFrame = 0;
		runTime = 0;
		if (!isOnGround() && jumpTexture.getSize().x)
		{
			const sf::IntRect frame = velocityY < 0 ? sf::IntRect(35, 0, 29, 21) : sf::IntRect(132, 0, 30, 21);
			setPose(legSprite, jumpTexture, frame, legsHeight, facingRight, 0.5f, 1.f);
		}
		else if (!isOnGround())
		{
			setPose(legSprite, runTexture, runFrames[velocityY < 0 ? 1 : 4], legsHeight, facingRight, 0.5f, 1.f);
		}
		else
			setPose(legSprite, legsTexture, fullFrame(legsTexture), legsHeight, facingRight, 0.5f, 1.f);
	}

	if (knifeTime >= 0)
	{
		knifeTime += dt;
		const int frame = static_cast<int>(knifeTime / KnifeFrameDuration);
		if (frame < static_cast<int>(knifeFrames.size()))
		{
			setPose(bodySprite, knifeTexture, knifeFrames[frame], torsoHeight,
				facingRight, frame < 2 ? 0.5f : 0.3f, 0.f);
			return;
		}
		knifeTime = -1;
	}

	if (fireTime > 0)
		setPose(bodySprite, fireTexture, fullFrame(fireTexture), torsoHeight, facingRight, 0.29f, 0.f);
	else if (heavyGun)
		setPose(bodySprite, machineGunTexture, fullFrame(machineGunTexture), torsoHeight, facingRight, 0.36f, 0.f);
	else
		setPose(bodySprite, idleTexture, fullFrame(idleTexture), torsoHeight, facingRight, 0.5f, 0.f);
}

void PlayerSoldier::render(int camX, int camY)
{
	if (!Renderer::window) return;
	if (bulletShow)
	{
		bulletSprite.setPosition(bulletX - camX, bulletY - camY);
		bulletSprite.setScale(bulletDirection ? 1.f : -1.f, 1.f);
		Renderer::window->draw(bulletSprite);
	}

	const float center = x + width / 2.f - camX;
	const float top = static_cast<float>(y - camY);
	legSprite.setPosition(center, top + height);
	bodySprite.setPosition(center, top + (height < 86 ? 3.f : 0.f));
	Renderer::window->draw(legSprite);
	Renderer::window->draw(bodySprite);
}

Marco::Marco()
	: PlayerSoldier(0, 86, 10000, "Sprites/4x upscaled/marcoIdle.png",
		"Sprites/4x upscaled/marcoIdleLeg.png", "Sprites/4x upscaled/marcoRunning.png",
		"Sprites/4x upscaled/marcoFire.png", "Sprites/4x upscaled/marcoKnife.png",
		"Sprites/4x upscaled/marcoMachinegun.png",
		{{{25, 0, 84, 79}, {129, 0, 95, 79}, {244, 0, 56, 79}, {320, 0, 76, 79},
			{416, 0, 103, 79}, {539, 0, 64, 79}}},
		{{{0, 0, 94, 114}, {111, 0, 95, 114}, {227, 0, 104, 114},
			{350, 0, 164, 114}, {534, 0, 193, 114}}})
{
	jumpTexture.loadFromFile("Sprites/leg/jump.png");
}

Tarma::Tarma()
	: PlayerSoldier(1, 86, 1000, "Sprites/4x upscaled/TarmaIdle.png",
		"Sprites/4x upscaled/tarmaLeg.png", "Sprites/4x upscaled/tarmaRunning.png",
		"Sprites/4x upscaled/tarmaFire.png", "Sprites/4x upscaled/tarmaKnife.png",
		"Sprites/4x upscaled/tarmaMachineGun.png",
		{{{34, 0, 84, 79}, {182, 0, 96, 79}, {346, 0, 56, 79}, {482, 0, 76, 79},
			{622, 0, 104, 79}, {798, 0, 64, 79}}},
		{{{1, 0, 96, 113}, {131, 0, 94, 113}, {258, 0, 103, 113},
			{398, 0, 163, 113}, {593, 0, 192, 113}}})
{
}

namespace {
const std::array<sf::IntRect, 6> FemaleRunFrames {{
	{10, 0, 88, 104}, {118, 0, 108, 104}, {246, 0, 68, 104}, {334, 0, 84, 104},
	{438, 0, 120, 104}, {578, 0, 72, 104}
}};
}

Eri::Eri()
	: PlayerSoldier(2, 79, 1000, "Sprites/4x upscaled/eriIdle.png",
		"Sprites/4x upscaled/eriLegIdle.png", "Sprites/4x upscaled/fiolinaRunning.png",
		"Sprites/4x upscaled/eriFire.png", "Sprites/4x upscaled/eriKnife.png",
		"Sprites/eriMachineGun.png", FemaleRunFrames,
		{{{0, 0, 96, 166}, {113, 0, 107, 166}, {240, 0, 172, 166},
			{432, 0, 184, 166}, {636, 0, 172, 166}}})
{
}

Fiolina::Fiolina()
	: PlayerSoldier(3, 79, 1000, "Sprites/4x upscaled/fiolinaIdle.png",
		"Sprites/4x upscaled/eriLegIdle.png", "Sprites/4x upscaled/fiolinaRunning.png",
		"Sprites/4x upscaled/fioFire.png", "Sprites/4x upscaled/fiolinaKnife.png",
		"Sprites/4x upscaled/fiolinaMachinegun.png", FemaleRunFrames,
		{{{0, 0, 87, 171}, {104, 0, 107, 171}, {231, 0, 172, 171},
			{423, 0, 184, 171}, {627, 0, 172, 171}}})
{
}
