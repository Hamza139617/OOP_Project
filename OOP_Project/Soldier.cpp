#include "Soldier.h"
#include "GameTextures.h"
#include "Renderer.h"
#include "Weapon.h"
#include "LevelManager.h"
#include <algorithm>
#include <cmath>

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
	: idleTexture(gameTexture(body)),legsTexture(gameTexture(legs)),runTexture(gameTexture(run)),
      fireTexture(gameTexture(fire)),knifeTexture(gameTexture(knife)),machineGunTexture(gameTexture(machineGun)),
      bulletTexture(gameTexture("Sprites/4x upscaled/bullet.png")),runFrames(running),knifeFrames(melee)
{
	type = character;
	grenades = character == 2 ? 20 : character == 1 ? 10 : 8;
	standingHeight = bodyHeight;
	setSize(32, bodyHeight);
	setHealth(initialHealth);
	bulletSprite.setTexture(bulletTexture);
	bulletSprite.setOrigin(0, bulletTexture.getSize().y / 2.f);
	updateAnimation(0);
}

bool PlayerSoldier::takeDamage(int damage)
{
    if (invincible || immunity > 0) return false;
    return DamagableEntity::takeDamage(damage);
}

int& PlayerSoldier::ammoField()
{
    if (currentWeapon < 0 && weaponCount > 0) return weapons[0]->ammoField();
    if (currentWeapon < 0) return reserveAmmo;
    return weapons[currentWeapon]->ammoField();
}

void PlayerSoldier::grantArsenal()
{
    Firearm* gifts[] = {new HeavyMachineGun(), new RocketLauncher(), new FlameShot(), new LaserGun()};
    for (auto* gift : gifts) addWeapon(gift);
    grenades = std::max(grenades, 20);
}

PlayerSoldier::~PlayerSoldier()
{
	for (Firearm* weapon : weapons) delete weapon;
}

void PlayerSoldier::addWeapon(Firearm* weapon)
{
	if (!weapon) return;
    for (int i = 0; i < weaponCount; ++i) {
        if (weapons[i]->getType() == weapon->getType()) {
            weapons[i]->ammoField() += weapon->getAmmo() * (type == 3 ? 3 : 2) / 2;
            delete weapon;
            currentWeapon = i;
            heavyGun = weaponKind() == 1;
            return;
        }
    }
    if (type == 3) weapon->ammoField() += weapon->getAmmo() / 2;
    if (weaponCount == static_cast<int>(weapons.size())) { delete weapon; return; }
    currentWeapon = weaponCount;
    weapons[weaponCount++] = weapon;
    heavyGun = weaponKind() == 1;
}

void PlayerSoldier::nextWeapon()
{
    do {
        currentWeapon = currentWeapon + 1 < weaponCount ? currentWeapon + 1 : -1;
    } while (currentWeapon >= 0 && getAmmo() <= 0);
    heavyGun = weaponKind() == 1;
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
	triggerHeld = false;
	setActive(true);
}

void PlayerSoldier::setCrouched(bool down)
{
    if (down && !isOnGround()) return;
    const int desired = down ? standingHeight * 3 / 5 : standingHeight;
    if (desired == height || !getCollisionLevel()) return;
    const int old = height;
    height = desired;
    if (!tryPlace(*getCollisionLevel(), x, y + old - desired)) height = old;
}

void PlayerSoldier::handleInput()
{
    handleInput(sf::Keyboard::isKeyPressed(sf::Keyboard::X));
}

void PlayerSoldier::handleInput(bool shoot)
{
    setCrouched(sf::Keyboard::isKeyPressed(sf::Keyboard::Down));
	const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
	const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
	applyControls(int(right) - int(left), pressed(sf::Keyboard::Up, jumpWasDown),
		shoot, pressed(sf::Keyboard::K, knifeWasDown),
		pressed(sf::Keyboard::E, enterWasDown));
    aimStep(1.5f * (int(sf::Keyboard::isKeyPressed(sf::Keyboard::W)) - int(sf::Keyboard::isKeyPressed(sf::Keyboard::S))));
}

int PlayerSoldier::weaponKind() const
{
    return currentWeapon < 0 ? 0 : weapons[currentWeapon]->getType() - 599;
}

void PlayerSoldier::equipKind(int kind)
{
    if(kind==0){currentWeapon=-1;heavyGun=false;return;}
    for(int i=0;i<weaponCount;++i) if(weapons[i]->getType()==599+kind && weapons[i]->getAmmo()>0) {
        currentWeapon=i;heavyGun=kind==1;return;
    }
}
void PlayerSoldier::usePower()
{
    if (power <= 0) { power = type == 1 ? 20.f : 10.f; if (type == 1) immunity = power; }
}

void PlayerSoldier::transform(int enemyKind)
{
    if (transformTime <= 0) { form = enemyKind; transformTime = 10.f; }
}

void PlayerSoldier::aimStep(float delta) { aim = std::clamp(aim + delta, 0.f, 90.f); }

void PlayerSoldier::throwGrenade()
{
    if (form == 30 || grenadeCooldown > 0 || !launchGrenadeFrom(*this)) return;
    knifeTime = -1;
    grenadeCooldown = .45f;
}

bool PlayerSoldier::launchGrenadeFrom(Entity& source)
{
    int& stock = type != 2 && fireBombSelected ? fireBombs : grenades;
    if (stock <= 0) return false;
    --stock;
    const auto kind = usesFireBomb() ? AttackKind::FireBomb : AttackKind::Grenade;
    const float radius = (type == 2 ? 4.5f : 3.f) * BLOCK_SIZE;
    source.emit(kind, 45.f, 350.f, 5, radius, 3.f);
    if (type == 2 && power > 0) {
        const float longerThrow = std::sqrt(350.f * 350.f + 2 * BLOCK_SIZE * GRAVITY);
        source.emit(kind, 45.f, longerThrow, 5, radius, 3.f);
    }
    return true;
}

void PlayerSoldier::supply(int amount, bool replace, Firearm* gun, bool asFireBomb)
{
    if(asFireBomb && type!=2)fireBombs+=amount;else grenades+=amount;
    if(replace && !invincible && currentWeapon>=0 && gun && weapons[currentWeapon]->getType()!=gun->getType()) {
        delete weapons[currentWeapon];
        for(int i=currentWeapon+1;i<weaponCount;++i)weapons[i-1]=weapons[i];
        weapons[--weaponCount]=nullptr;currentWeapon=-1;
    }
    if (replace || !gun) { addWeapon(gun); return; }
    if (currentWeapon < 0) {
        // The pistol has infinite ammo. Keep it selected and store the crate weapon for C.
        addWeapon(gun);
        equipKind(0);
        return;
    }
    weapons[currentWeapon]->ammoField() += gun->getAmmo() * (type == 3 ? 3 : 2) / 2;
    delete gun;
}

void PlayerSoldier::extraControls(bool grenade, bool powerKey, bool cycle, bool accept, bool keep)
{
    if (grenade) throwGrenade();
    if (powerKey) usePower();
    if (cycle) nextWeapon();
    wantsSupplies = accept || keep;
    keepWeapon = keep;
}

void PlayerSoldier::applyControls(int movement, bool jump, bool shoot, bool melee, bool enter)
{
    velocityX = std::clamp(movement, -1, 1) * MoveSpeed * (height < standingHeight ? .38f : 1.f) * (type == 1 ? .8f : 1.f) * (form == 28 ? .5f : 1.f);
    if (velocityX != 0) facingRight = velocityX > 0;
    if (jump && height==standingHeight && (isOnGround() || (getCollisionLevel() && getCollisionLevel()->getBlock(int(std::floor((x+width*.5f)/BLOCK_SIZE)),(y+height/2)/BLOCK_SIZE)==BLOCK_WATER))) velocityY = JUMP_FORCE;
    enterRequested = enter;
    if (melee && knifeCooldown <= 0 && (type != 2 || form == 30)) {
        knifeTime = 0; knifeCooldown = 0.5f;
        emit(AttackKind::Knife, 0, 0, type == 3 ? 1.5f : 2.f, 0, .02f);
        outgoing.back().piercing = type == 0;
    }
    // A rocket consumes a trigger press only when it actually launches. A press made
    // during reload or while using a different gun must not lock the next shot.
    if (!shoot || weaponKind()!=2 || form==30) triggerHeld=false;
    if (!shoot || form == 30) return;
    const bool continuing = cooldown > 0;
    if (continuing && !(flameCharged && weaponKind() == 3)) return;
    if (!continuing) {
        if (currentWeapon >= 0 && getAmmo() <= 0) { currentWeapon = -1; heavyGun = false; }
        if (weaponKind()==2 && triggerHeld) return;
        triggerHeld = weaponKind()==2;
        const float rates[] = {4, 8, .5f, 4, 1};
        const float mod = type == 0 ? 1.25f : type == 2 ? .8f : type == 3 ? 1.1f : 1.f;
        cooldown = 1.f / (rates[weaponKind()] * mod * (type == 3 && power > 0 ? 2.f : 1.f));
        if (currentWeapon >= 0) --weapons[currentWeapon]->ammoField();
        flameCharged = weaponKind() == 3;
    }
    fireTime = FireDuration;
    auto fire = [&] {
        if (flameCharged) {
            // One ammo charge supplies a continuous stream while the trigger is held.
            emit(AttackKind::FlameStream, aim, float(FlameShot::LENGTH * BLOCK_SIZE),
                 float(FlameShot::DAMAGE_RATE), 0, 0);
            outgoing.back().pulse = continuing ? cooldown : 0.f;
        } else if (weaponKind() == 2) {
            emit(AttackKind::Rocket, aim, 560.f, 5, 48.f, 1.2f);
        } else {
            emit(weaponKind() == 4 ? AttackKind::Beam : AttackKind::Bullet, aim, 1200.f, 3, 0, 1.2f);
        }
    };
    fire();
    if (type == 0 && power > 0) { facingRight = !facingRight; fire(); facingRight = !facingRight; }
}

void PlayerSoldier::advanceCombatTimers(float dt)
{
    cooldown = std::max(0.f, cooldown-dt);
    grenadeCooldown = std::max(0.f, grenadeCooldown-dt);
    knifeCooldown = std::max(0.f, knifeCooldown-dt);
    transformTime = std::max(0.f, transformTime-dt);
    if (transformTime == 0) form = 0;
}

void PlayerSoldier::update(float dt)
{
	updateDamageState(dt);
    advanceCombatTimers(dt);
    power = std::max(0.f, power - dt);
	immunity = std::max(0.f, immunity - dt);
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
	const float legsHeight = height * (height < standingHeight ? .39f : .46f);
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
		if (!isOnGround() && jumpTexture && jumpTexture->getSize().x)
		{
			const sf::IntRect frame = velocityY < 0 ? sf::IntRect(35, 0, 29, 21) : sf::IntRect(132, 0, 30, 21);
			setPose(legSprite, *jumpTexture, frame, legsHeight, facingRight, 0.5f, 1.f);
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

    if (grenadeCooldown > 0 && form != 30) {
        const int frame = std::clamp(int((.45f - grenadeCooldown) * 6.f / .45f), 0, 5);
        setPose(bodySprite, gameTexture("Sprites/grenade-throw.png"), {frame * 40, type * 34, 40, 34},
                torsoHeight, facingRight, .5f, 0.f);
        return;
    }

	if (fireTime > 0)
		setPose(bodySprite, fireTexture, fullFrame(fireTexture), torsoHeight, facingRight, 0.29f, 0.f);
	else if (heavyGun)
		setPose(bodySprite, machineGunTexture, fullFrame(machineGunTexture), torsoHeight, facingRight, 0.36f, 0.f);
	else
		setPose(bodySprite, idleTexture, fullFrame(idleTexture), torsoHeight, facingRight, 0.5f, 0.f);
}

void PlayerSoldier::presentAt(Entity& actor,float dt,sf::Color tint)
{
    if(const Level* lev=getCollisionLevel())tryPlace(*lev,actor.getX(),actor.getY());
    else setPos(actor.getX(),actor.getY());setVel(actor.getSpeedX(),actor.getSpeedY());
    setFacing(actor.isFacingRight());actorTint=tint;updateAnimation(dt);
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
	const auto tint = form == 30 ? sf::Color(218,197,149) : form == 28 ? sf::Color(140,201,152) : actorTint;
    bodySprite.setColor(tint); legSprite.setColor(tint);
    Renderer::window->draw(legSprite);
	Renderer::window->draw(bodySprite);
}

Marco::Marco()
	: PlayerSoldier(0, 86, BASE_HP, "Sprites/4x upscaled/marcoIdle.png",
		"Sprites/4x upscaled/marcoIdleLeg.png", "Sprites/4x upscaled/marcoRunning.png",
		"Sprites/4x upscaled/marcoFire.png", "Sprites/4x upscaled/marcoKnife.png",
		"Sprites/4x upscaled/marcoMachinegun.png",
		{{{25, 0, 84, 79}, {129, 0, 95, 79}, {244, 0, 56, 79}, {320, 0, 76, 79},
			{416, 0, 103, 79}, {539, 0, 64, 79}}},
		{{{0, 0, 94, 114}, {111, 0, 95, 114}, {227, 0, 104, 114},
			{350, 0, 164, 114}, {534, 0, 193, 114}}})
{
	jumpTexture=&gameTexture("Sprites/leg/jump.png");
}

Tarma::Tarma()
	: PlayerSoldier(1, 86, BASE_HP * 4 / 5, "Sprites/4x upscaled/TarmaIdle.png",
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
	: PlayerSoldier(2, 79, BASE_HP, "Sprites/4x upscaled/eriIdle.png",
		"Sprites/4x upscaled/eriLegIdle.png", "Sprites/4x upscaled/fiolinaRunning.png",
		"Sprites/4x upscaled/eriFire.png", "Sprites/4x upscaled/eriKnife.png",
		"Sprites/eriMachineGun.png", FemaleRunFrames,
		{{{0, 0, 96, 166}, {113, 0, 107, 166}, {240, 0, 172, 166},
			{432, 0, 184, 166}, {636, 0, 172, 166}}})
{
}

Fiolina::Fiolina()
	: PlayerSoldier(3, 79, BASE_HP, "Sprites/4x upscaled/fiolinaIdle.png",
		"Sprites/4x upscaled/eriLegIdle.png", "Sprites/4x upscaled/fiolinaRunning.png",
		"Sprites/4x upscaled/fioFire.png", "Sprites/4x upscaled/fiolinaKnife.png",
		"Sprites/4x upscaled/fiolinaMachinegun.png", FemaleRunFrames,
		{{{0, 0, 87, 171}, {104, 0, 107, 171}, {231, 0, 172, 171},
			{423, 0, 184, 171}, {627, 0, 172, 171}}})
{
}
