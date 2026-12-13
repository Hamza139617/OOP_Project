#include "Vehicle.h"
#include "GameTextures.h"
#include "Renderer.h"
#include "Soldier.h"
#include "LevelManager.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float PilotSpeed = 180.f;
constexpr float EnemySpeed = 60.f;
constexpr float ShotSpeed = 1200.f;
constexpr float FrameDuration = 0.08f;
}

Vehicle::Vehicle(int kind, sf::Vector2i size, const char* body, const char* bullet,
	std::initializer_list<sf::IntRect> frameRects)
	: bulletTexture(gameTexture(bullet)),frames(frameRects)
{
	type = kind;
	setSize(size.x, size.y);
	vehicleSprite.setTexture(gameTexture(body));

	bulletSprite.setTexture(bulletTexture);
	const auto bulletSize = bulletTexture.getSize();
	bulletScale = bulletSize.x > 64 ? 0.45f : 1.f;
	bulletSprite.setOrigin(0.f, bulletSize.y / 2.f);
}

int Vehicle::getBulletWidth() const { return static_cast<int>(bulletTexture.getSize().x * bulletScale); }
int Vehicle::getBulletHeight() const { return static_cast<int>(bulletTexture.getSize().y * bulletScale); }

bool Vehicle::tryEnter(PlayerSoldier& player)
{
	if (occupier || isEnemy()) return false;
	if (player.getType()==1 && health==maxHealth) { health=120; maxHealth=120; }
	independentAim = false;
	occupier = &player;
    if (hasAirTurret()) {
        const auto direction = gunDirection();
        aimFlyer(direction.x, direction.y);
    }
	enterWasDown = true;
	player.setActive(false);
	return true;
}

void Vehicle::exitVehicle()
{
	if (!occupier) return;
	const int exitX = x + (width - occupier->getW()) / 2;
	const int exitY = std::max(0, y + height - occupier->getH());
	if (const Level* level = getCollisionLevel())
	{
		if (!occupier->tryPlace(*level, exitX, exitY))
			occupier->placeOnTerrain(*level, exitX);
	}
	else
		occupier->setPos(exitX, exitY);

	occupier->setVel(0, 0);
	// A rotating vehicle gun can point behind or below the pilot. Start on foot facing
	// the vehicle's direction instead of clamping a rearward angle to straight up.
	occupier->aim=0;
	occupier->setFacing(facingRight);
	occupier->finishVehicleExit();
	if (maxHealth == 120) { health = std::max(1, health * 100 / 120); maxHealth = 100; }
	occupier = nullptr;
	setVel(0, 0);
}

void Vehicle::handlePilotInput(bool flying, float dt)
{
	const bool enter = sf::Keyboard::isKeyPressed(sf::Keyboard::E);
	const bool shot = sf::Keyboard::isKeyPressed(sf::Keyboard::X);
	const int movement = int(sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
		- int(sf::Keyboard::isKeyPressed(sf::Keyboard::Left));
	const int vertical = (flying ? int(sf::Keyboard::isKeyPressed(sf::Keyboard::Down)):0)
		- int(sf::Keyboard::isKeyPressed(sf::Keyboard::Up));
    const int turn = int(sf::Keyboard::isKeyPressed(sf::Keyboard::W)) - int(sf::Keyboard::isKeyPressed(sf::Keyboard::S));
    const bool mouseFire = hasAirTurret() && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    if (!mouseFire) {
        rotateAim(float(turn) * 90.f * dt);
        if (hasAirTurret()) {
            const int dx = int(sf::Keyboard::isKeyPressed(sf::Keyboard::L)) - int(sf::Keyboard::isKeyPressed(sf::Keyboard::J));
            const int dy = int(sf::Keyboard::isKeyPressed(sf::Keyboard::K)) - int(sf::Keyboard::isKeyPressed(sf::Keyboard::I));
            if (dx || dy) aimFlyer(float(dx), float(dy));
        }
    }
    applyPilotControls(movement, vertical, shot || mouseFire, enter && !enterWasDown);
	enterWasDown = enter;
	shotWasDown = shot;
}

void Vehicle::applyPilotControls(int movement, int vertical, bool shoot, bool exit)
{
	if (!occupier) return;
	if (exit) { exitVehicle(); return; }
	velocityX = std::clamp(movement, -1, 1) * PilotSpeed;
	if (velocityX != 0) facingRight = velocityX > 0;
	if (type == 60 && vertical<0 && isOnGround())velocityY=JUMP_FORCE*.8f;
	if (type >= 61 && type <= 63) velocityY = std::clamp(vertical, -1, 1) * PilotSpeed;
	if (shoot) startShot();
}

void Vehicle::rotateAim(float degrees)
{
    if (!occupier || degrees == 0) return;
    if (hasAirTurret()) {
        const auto dir = gunDirection();
        bearing = std::remainder(std::atan2(dir.y, dir.x) - degrees * float(PI / 180.), float(2 * PI));
        independentAim = true;
    } else if (type == 60) {
        occupier->aim = std::fmod(occupier->aim + degrees + 360.f, 360.f);
    } else {
        occupier->aim = std::clamp(occupier->aim + degrees, -90.f, 90.f);
    }
}

void Vehicle::aimFlyer(float dx, float dy)
{
    if (!hasAirTurret() || !occupier || (dx == 0 && dy == 0)) return;
    bearing = std::atan2(dy, dx);
    independentAim = true;
}

sf::Vector2f Vehicle::gunDirection() const
{
    if (hasAirTurret() && independentAim) return {std::cos(bearing), std::sin(bearing)};
    float angle = occupier ? occupier->aim * float(PI / 180.) : 0.f;
    return {(facingRight ? 1.f : -1.f) * std::cos(angle), -std::sin(angle)};
}

sf::Vector2f Vehicle::gunMuzzle() const
{
    return sf::Vector2f(x + width * .5f, y + height * .5f) + gunDirection() * (height * .44f);
}

void Vehicle::startShot()
{
	if (gunTimer > 0) return;
    if (occupier) {
        const bool airTurret = hasAirTurret();
        const float speed = airTurret ? 600.f : 1200.f;
        emit(AttackKind::Bullet, occupier->aim, speed, 3, 0, 2.f);
        auto& shot = outgoing.back();
        if (airTurret) {
            const auto muzzle = gunMuzzle(), direction = gunDirection();
            shot.x = muzzle.x; shot.y = muzzle.y;
            shot.vx = direction.x * speed; shot.vy = direction.y * speed;
        } else if (std::cos(occupier->aim * float(PI/180.)) < 0) {
            shot.x = float(x + (facingRight ? 0 : width));
        }
        gunTimer = (occupier->getType()==1 ? .10f : .125f);
        return;
    }
    if (bulletShow) return;
    bulletShow = true;
	bulletDirection = facingRight;
	bulletX = static_cast<float>(bulletDirection ? x + width : x - 1);
	bulletY = y + height / 2.f;
}

void Vehicle::moveVehicle(float dt, bool gravity, bool step)
{
	gunTimer -= dt; ordnanceTimer -= dt; updateDamageState(dt);
	if (gravity) applyGravity(dt);
	velocityY = std::min(velocityY, MAX_FALL);
	moveWithTerrain(dt, step);

	if (velocityX != 0 && isOnGround())
	{
		frameTime += dt;
		if (frameTime >= FrameDuration)
		{
			frameTime -= FrameDuration;
			frameIndex = (frameIndex + 1) % frames.size();
		}
	}
	else
	{
		frameTime = 0;
		frameIndex = 0;
	}
	if (bulletShow)
		bulletShow = advanceShot(bulletX, bulletY, bulletDirection ? ShotSpeed : -ShotSpeed, dt, SCREEN_W);
}

void Vehicle::render(int camX, int camY)
{
	const auto frame = frames[frameIndex];
	const auto* enemy = dynamic_cast<const EnemyVehicle*>(this);
	vehicleSprite.setColor(enemy && enemy->braced ? sf::Color(120, 216, 255) : sf::Color::White);
	vehicleSprite.setTextureRect(frame);
	vehicleSprite.setScale((facingRight ? 1.f : -1.f) * width / frame.width,
		static_cast<float>(height) / frame.height);
	vehicleSprite.setOrigin(frame.width / 2.f, static_cast<float>(frame.height));
	vehicleSprite.setPosition(x + width / 2.f - camX, static_cast<float>(y + height - camY));
	if (vehicleSprite.getGlobalBounds().intersects({0, 0, SCREEN_W, SCREEN_H}))
		Renderer::window->draw(vehicleSprite);

    if (hasAirTurret() && occupier) {
        const auto dir = gunDirection();
        const auto muzzle = gunMuzzle() - sf::Vector2f(float(camX), float(camY));
        const float angle = std::atan2(dir.y, dir.x) * float(180./PI);
        sf::RectangleShape barrel({height * .44f, 5.f});
        barrel.setOrigin(0, 2.5f); barrel.setPosition(muzzle - dir * (height * .44f));
        barrel.setRotation(angle); barrel.setFillColor({120,156,161}); Renderer::window->draw(barrel);
        if (gunTimer > .055f) {
            sf::ConvexShape flash(4); flash.setPoint(0,{0,0}); flash.setPoint(1,{6,-5});
            flash.setPoint(2,{20,0}); flash.setPoint(3,{6,5}); flash.setPosition(muzzle);
            flash.setRotation(angle); flash.setFillColor({255,221,126}); Renderer::window->draw(flash);
        }
    }
	if (bulletShow)
	{
		bulletSprite.setScale(bulletDirection ? bulletScale : -bulletScale, bulletScale);
		bulletSprite.setPosition(bulletX - camX, bulletY - camY);
		Renderer::window->draw(bulletSprite);
	}
}

void EnemyVehicle::moveTowardPlayer(int playerX)
{
	targetX = playerX;
	hasTarget = true;
}

void EnemyVehicle::attackAt(Entity& target, float dt)
{
    const int dx = std::abs(targetX-x);
    if (braced || (attackWait -= dt) > 0 || dx > 700) return;
    const float angle = neuralControl ? intent[neat::Aim]*100.f : std::atan2(y + height*.4f-target.getY()-target.getH()*.4f, float(std::max(1,dx)))*float(180./PI);
    if (type == 71) { if (dx>100) return; emit(AttackKind::Grenade,-80,80,5,48,3); }
    else if (type == 80 && dx < 160) emit(AttackKind::Flame,angle,440,2,0,.28f);
    else {
        if(type==70){emit(AttackKind::Rocket,48.f,std::sqrt(GRAVITY*std::max(30,dx)),5,48,4);outgoing.back().pulse=GRAVITY;}
        else emit(AttackKind::Rocket,angle,360,5,48,3);
        if (type == 81 || type == 80) emit(AttackKind::FireBomb,40,290,5,48,3);
        if (type == 82) { emit(AttackKind::Bullet,angle,640,3); facingRight=!facingRight; emit(AttackKind::Bullet,-angle,640,3); facingRight=!facingRight; }
    }
    attackWait = (type == 82 ? .8f : 2.4f) * (tactic==1 ? .55f : 1.f);
}
void EnemyVehicle::update(float dt)
{
    const bool fly = type == 71 || type == 81;
    const bool swim = type == 72 || type == 82;
    if (hasTarget) {
        facingRight = targetX > x;
        const int distance=std::abs(targetX-x);
        const float direction=facingRight?1.f:-1.f;
        velocityX = distance < (fly ? 30 : 430) ? 0 : direction*EnemySpeed;
        if(tactic==0 && distance<420)velocityX=-direction*EnemySpeed; // Invite pursuit.
        if(tactic==2 && distance>48)velocityX=direction*EnemySpeed*1.6f;
        if(neuralControl){velocityX=intent[neat::Move]*EnemySpeed;facingRight=intent[neat::Turn]>=0;}
        if(braced)velocityX=0;
    }
    if (fly || swim) velocityY=std::clamp(((fly ? 100.f : 590.f)-y)*2,-80.f,80.f);
    moveVehicle(dt,!fly && !swim,true);
}

void Vehicle::launchMissile()
{
    if (!occupier || ordnanceTimer > 0) return;
    if (type == 60) {
        if (occupier->launchGrenadeFrom(*this)) ordnanceTimer = .8f;
        return;
    }
    int slot = missileSlot();
    if (missiles[slot] <= 0) return;
    --missiles[slot];
    ordnanceTimer=.5f;
    emit(AttackKind::Rocket,slot == 1 ? 90.f : slot == 2 ? -24.f : 0.f,460,5,48,3);
    if (hasAirTurret()) {
        auto& shot = outgoing.back();
        const auto muzzle = gunMuzzle(), dir = gunDirection();
        shot.x = muzzle.x; shot.y = muzzle.y; shot.vx = 460.f * dir.x; shot.vy = 460.f * dir.y;
    }
    if (slot == 2) outgoing.back().pulse = -300; // acceleration towards the surface
}

void Vehicle::setAppearance(const char* path, sf::IntRect frame)
{
    vehicleSprite.setTexture(gameTexture(path),true);
    frames.assign(1,frame); frameIndex=0;
}

Mariner::Mariner() : AerialVehicle(62,{120,72},"Sprites/4x upscaled/subMaring.png","Sprites/metalSlugBullet.png",{{0,0,371,184}}) {}
void Mariner::update(float dt)
{
    const bool wet = getCollisionLevel() && getCollisionLevel()->getBlock(int(std::floor((x+width*.5f)/BLOCK_SIZE)),(y+height/2)/BLOCK_SIZE)==BLOCK_WATER;
    if (wet && getOccupier()) velocityX *= 1.35f;
    moveVehicle(dt,!wet || !getOccupier(),true);
}
int Amphibious::currentForm() const
{
    const bool wet = getCollisionLevel() && getCollisionLevel()->getBlock(int(std::floor((x+width*.5f)/BLOCK_SIZE)),(y+height/2)/BLOCK_SIZE)==BLOCK_WATER;
    return wet ? 2 : isOnGround() && velocityY >= 0 ? 0 : 1;
}
void Amphibious::update(float dt)
{
    const int form = currentForm();
    if (form != lastForm) {
        if (form == 2) setAppearance("Sprites/4x upscaled/subMaring.png",{0,0,371,184});
        else if (form == 0) setAppearance("Sprites/metal_slug_forward.png",{0,0,58,55});
        else setAppearance("Sprites/slug_flyer_idle.png",{0,0,79,47});
        lastForm = form;
    }
    moveVehicle(dt,!getOccupier(),true);
}
FlyingTara::FlyingTara() : EnemyVehicle(71,{90,52},"Sprites/4x upscaled/flyingTara.png","Sprites/metalSlugBullet.png",{{0,0,319,145}}) {setHealth(5);}
EnemySub::EnemySub() : EnemyVehicle(72,{100,54},"Sprites/4x upscaled/subMaring.png","Sprites/metalSlugBullet.png",{{0,0,371,184}}) {setHealth(7);}

MetalSlug::MetalSlug()
	: GroundVehicle(60, {140, 112}, "Sprites/metal_slug_forward.png", "Sprites/metalSlugBullet.png",
		{{0, 0, 58, 55}, {63, 0, 59, 55}, {127, 0, 59, 55}, {191, 0, 60, 55}})
{
}

slugFlyer::slugFlyer()
	: AerialVehicle(61, {132, 78}, "Sprites/slug_flyer_idle.png",
		"Sprites/4x upscaled/flyingTaraMissile.png", {{0, 0, 79, 47}})
{
	missiles[0]=4;
}

Bradley::Bradley()
	: EnemyVehicle(70, {142, 95}, "Sprites/4x upscaled/bradleyMoving.png",
		"Sprites/4x upscaled/flyingTaraMissile.png",
		{{22, 0, 316, 218}, {346, 0, 316, 218}, {670, 0, 316, 218}, {994, 0, 316, 218}})
{
	setHealth(7);
}

Iron::Iron()
	: EnemyVehicle(80, {180, 114}, "Sprites/4x upscaled/ironMoving.png",
		"Sprites/4x upscaled/flyingTaraMissile.png",
		{{4, 0, 176, 114}, {185, 0, 175, 114}, {365, 0, 176, 114}, {546, 0, 175, 114}})
{
	setHealth(30);
}
