#include"Entity.h"
#include "CombatPolicy.h"
#include "GameTextures.h"
#include <cstdlib>
#include<iostream>
#include "Collectible.h"
#include "InteractableObject.h"
#include "Renderer.h"
#include "Wingman.h"
#include "Enemy.h"
#include "Vehicle.h"
#include "Soldier.h"
#include "LevelManager.h"
#include <algorithm>
#include <cmath>

namespace {
bool blocksBody(const Level& level, int x, int y, int width, int height)
{
	if ((!level.generator && (x < 0 || x + width > level.width * BLOCK_SIZE)) || y < 0 ||
		y + height > level.height * BLOCK_SIZE)
		return true;

	for (int row = y / BLOCK_SIZE; row <= (y + height - 1) / BLOCK_SIZE; ++row)
	{
		for (int col = int(std::floor(double(x)/BLOCK_SIZE)); col <= int(std::floor(double(x+width-1)/BLOCK_SIZE)); ++col)
		{
			const char tile = level.getBlock(col, row);
			if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE)
				return true;
		}
	}
	return false;
}
}

bool Entity::tryPlace(const Level& level, int newX, int newY)
{
	if (blocksBody(level, newX, newY, width, height))
		return false;
	setPos(newX, newY);
	collisionLevel = &level;
	onGround = blocksBody(level, x, y + 1, width, height);
	return true;
}

void Entity::placeOnTerrain(const Level& level, int spawnX)
{
    const int maxX=std::max(0,level.width*BLOCK_SIZE-width);
    if(!level.generator)spawnX=std::clamp(spawnX,0,maxX);
    // Search neighboring columns when the roof or a tall ridge blocks the requested footprint.
    for(int search=0;search<level.width*2;++search) {
        int candidate=spawnX+((search+1)/2)*(search%2?BLOCK_SIZE:-BLOCK_SIZE);
        if(!level.generator && (candidate<0||candidate>maxX))continue;
        if(blocksBody(level,candidate,0,width,height))continue;
        int top=0;
        while(!blocksBody(level,candidate,top+1,width,height))++top;
        if(tryPlace(level,candidate,top)){setVel(0,0);return;}
    }
    setVel(0,0);
}

void Entity::moveWithTerrain(float dt, bool allowStep)
{
    float horizontal = 1.f, vertical = 1.f;
    if (collisionLevel && !isVehicle()) {
        const int col=int(std::floor((x+width*.5f)/BLOCK_SIZE));
        if (collisionLevel->getBlock(col,(y+height-1)/BLOCK_SIZE)==BLOCK_WATER) {
            horizontal=.80f;
            if (collisionLevel->getBlock(col,(y+height/2)/BLOCK_SIZE)==BLOCK_WATER) {
                horizontal=.68f; vertical=.65f;
            }
        }
    }
    remainderX += velocityX * dt * horizontal;
    remainderY += velocityY * dt * vertical;
	const int dx = static_cast<int>(remainderX);
	const int dy = static_cast<int>(remainderY);
	remainderX -= dx;
	remainderY -= dy;

	if (!collisionLevel)
	{
		x += dx;
		y += dy;
		onGround = false;
		return;
	}

	const Level& level = *collisionLevel;
	const int stepX = dx < 0 ? -1 : 1;
	const int stepY = dy < 0 ? -1 : 1;
	for (int i = 0; i < std::abs(dx); ++i)
	{
		if (blocksBody(level, x + stepX, y, width, height))
		{
			int rise = 0;
			if (allowStep && velocityY >= 0 && blocksBody(level, x, y + 1, width, height))
			{
				for (int candidate = 1; candidate <= MAX_STEP; ++candidate)
				{
					if (blocksBody(level, x, y - candidate, width, height))
						break;
					if (!blocksBody(level, x + stepX, y - candidate, width, height))
					{
						rise = candidate;
						break;
					}
				}
			}
			if (rise == 0)
			{
				velocityX = remainderX = 0;
				break;
			}
			y -= rise;
		}
		x += stepX;
	}

	for (int i = 0; i < std::abs(dy); ++i)
	{
		if (blocksBody(level, x, y + stepY, width, height))
		{
			velocityY = remainderY = 0;
			break;
		}
		y += stepY;
	}

	// Half-open bounds allow exact contact while preserving support at either edge.
	onGround = velocityY >= 0 && blocksBody(level, x, y + 1, width, height);
	if (onGround)
		velocityY = remainderY = 0;
}

bool Entity::advanceShot(float& shotX, float shotY, float speed, float dt, float range) const
{
	const float nextX = shotX + speed * dt;
	if (std::abs(nextX - x) >= range)
		return false;
	if (collisionLevel)
	{
		const int first = static_cast<int>(std::floor(std::min(shotX, nextX)));
		const int last = static_cast<int>(std::floor(std::max(shotX, nextX)));
		const int rowY = static_cast<int>(std::floor(shotY));
		if (blocksBody(*collisionLevel, first, rowY, last - first + 1, 1))
			return false;
	}
	shotX = nextX;
	return true;
}

DamagableEntity::DamagableEntity() :health(BASE_HP), maxHealth(BASE_HP), damageState(HEALTHY), stateTimer(0.0f) {}
bool DamagableEntity::takeDamage(int dmg)
{
	if (damageState == DEAD) // dead
	{
		return false;
	}
	if (stateTimer > 0.0f)
	{
		damageState++;
		if (damageState >= DEAD)
		{
			damageState = DEAD;
			active = false;
			return true;
		}
		stateTimer = DAMAGE_WINDOW;
	}
	else
	{
		health -= dmg;
		if (health <= 0)
		{
			health = 0;
			damageState = DEAD;
			active = false;
			return true;
		}
		stateTimer = DAMAGE_WINDOW;
		damageState = INJURED;

	}
	if (damageState == DEAD)
	{
		active = false;
		return true;
	}
	return false;
}
void DamagableEntity::updateDamageState(float t)
{
	if (stateTimer > 0.0f)
	{
		stateTimer -= t;
		if (stateTimer <= 0.0f)
		{
			stateTimer = 0.0f;
			if (damageState != DEAD)
				damageState = HEALTHY;
		}
	}
}
bool DamagableEntity::isDead()const { return damageState == DEAD; }
int DamagableEntity::getHealth()const { return health; }
int DamagableEntity::getMaxHealth()const { return maxHealth; }
int DamagableEntity::getDamageState()const { return damageState; }
void DamagableEntity::setHealth(int hp) { health = hp; maxHealth = hp; }
void DamagableEntity::heal(int hp)
{
	health += hp;
	if (health > maxHealth)health = maxHealth;
}

void EntityManager::detach(Entity* entity)
{
	std::erase(entities, entity);
}

void EntityManager::remove(Entity* entity)
{
	const auto found = std::find(entities.begin(), entities.end(), entity);
	if (found == entities.end()) return;
	delete *found;
	entities.erase(found);
}

void EntityManager::cleanup(const Entity* retained)
{
	const auto end = std::remove_if(entities.begin(), entities.end(), [retained](Entity* entity) {
		if (entity == retained || entity->isActive()) return false;
		delete entity;
		return true;
	});
	entities.erase(end, entities.end());
}

void Entity::emit(AttackKind kind, float angle, float speed, float damage, float radius, float life)
{
    const float radians = angle * float(PI / 180.);
    outgoing.push_back({kind, float(x + (facingRight ? width : 0)), y + height * .4f,
        (facingRight ? 1.f : -1.f) * speed * std::cos(radians), -speed * std::sin(radians),
        damage, radius, life, isEnemy(), false, !isOnGround()});
}

void EntityManager::flash(float x, float y, int kind, bool right, float direction)
{
    if (flashes.size() >= 64) flashes.erase(flashes.begin());
    flashes.push_back({x,y,0,direction,kind,right});
}

void EntityManager::update(float dt, const Level* level)
{
    soundEvents.reset();
    pickups = {};
    reserveReturned=false;
    for (auto& fx : flashes) fx.age += dt;
    std::erase_if(flashes, [](const ImpactFlash& fx){return fx.age >= (fx.kind == 30 ? .72f : .33f);});
    PlayerSoldier* player = nullptr;
    Vehicle* occupied = nullptr;
    for (Entity* entity : entities) {
        if (auto* soldier = dynamic_cast<PlayerSoldier*>(entity)) player = soldier;
        if (auto* vehicle = dynamic_cast<Vehicle*>(entity); vehicle && vehicle->getOccupier()) occupied = vehicle;
    }
    if (!player || !level) return;
    if (player->isActive() && player->getInVehicle()) {
        for (Entity* entity : entities) {
            auto* vehicle = dynamic_cast<Vehicle*>(entity);
            if (vehicle && vehicle->isActive() && !vehicle->isEnemy() && vehicle->getBounds().overlaps(player->getBounds()) && vehicle->tryEnter(*player)) { occupied = vehicle; break; }
        }
    }
    Entity& target = occupied ? static_cast<Entity&>(*occupied) : static_cast<Entity&>(*player);
    // The pilot is inactive during the actor update, but their reload and form timers still run.
    if (occupied) player->advanceCombatTimers(dt);
    std::vector<Entity*> drops;
    int ignored=0;
    for(auto* e:entities)if(e->isActive() && e->reserved)++ignored;
    reserveArrival=std::max(0.f,reserveArrival-dt);
    if(ignored>=3)counterattack+=dt;
    const bool rally=ignored>=3 && counterattack>=4.f;
    if(rally)counterattack=0;
    for (Entity* e : entities) {
        if (!e->isActive()) continue;
        e->setCollisionLevel(level);
        e->contactWait = std::max(0.f, e->contactWait - dt);
        if (e->dormant > 0) { e->dormant -= dt; continue; }
        if (e->retreating) continue;
        if (e->isEnemy()) {
            const int separation=std::abs(e->getX()-target.getX());
            const bool onscreen=!terrain || (e->getX()+e->getW()>=terrain->getCamX() && e->getX()<terrain->getCamX()+SCREEN_W);
            if(!e->isBoss() && !e->minion) {
                if(e->seen && !onscreen && separation>650 && !e->reserved) {
                    e->reserved=true;e->reservedTime=e->wounded?3.f:12.f; e->grudge=e->wounded;
                }
                if(e->reserved){
                    e->reservedTime-=dt;
                    if(reserveArrival>0 || (!rally && e->reservedTime>0))continue;
                    reserveArrival=4.5f;
                    reserveReturned=true;
                    e->reserved=false;e->seen=false;
                    int entry=target.getX()+(target.isFacingRight()?-1:1)*(420+int(random()%150));
                    e->placeOnTerrain(*level,level->reinforcementX(entry,target.getX()));
                    if (e->grudge && e->getType()!=30) {
                        e->getHealth() += 2;
                        if (e->getType()==26) e->getHealth() = std::min(5, e->getHealth());
                    }
                    e->attackWait=std::max(e->attackWait,1.5f);
                }
                if(onscreen)e->seen=true;
            }
            if (!target.isActive() || separation>SCREEN_W+160) continue;
            // Drones control their altitude directly and fixed turrets must stay on the floor.
            auto* robot = dynamic_cast<FactoryRobot*>(e);
            if (robot) robot->trackAltitude(target.getY());
            if(enemyNet){
                e->neuralControl=true;
                if((e->decisionWait-=dt)<=0){
                    e->intent=enemyNet->activate(combat::enemyView(*e,target,*level,shots));
                    e->decisionWait=.1f;
                }
                e->moveTowardPlayer(target.getX());
                if(std::abs(e->intent[neat::Turn])>.15f)e->setFacing(e->intent[neat::Turn]>0);
                if(!robot && e->intent[neat::Jump]>.25f && e->isOnGround())e->addVel(0,JUMP_FORCE);
            } else {
                if((e->pursuitTime-=dt)<=0){
                    e->pursuitTime=.55f+float(random()%140)/100.f;
                    e->pursuitOffset=e->grudge?0:int(random()%141)-70;
                    e->pace=e->grudge?1.35f:.70f+float(random()%66)/100.f;
                    if(!robot && e->isOnGround() && e->wounded && random()%4==0)e->addVel(0,JUMP_FORCE*.75f);
                }
                e->moveTowardPlayer(target.getX()+e->pursuitOffset);
            }
            auto* guard = dynamic_cast<shieldedSoldier*>(e);
            const bool reloading = guard && guard->reloadShield(target, dt, random);
            if (!reloading && (!enemyNet || e->intent[neat::Shoot] > .25f)) e->attackAt(target, dt);
            else e->attackWait = std::max(0.f, e->attackWait - dt);
        }
        e->update(dt);
        const auto* firingVehicle = dynamic_cast<const Vehicle*>(e);
        const bool airTurret = firingVehicle && firingVehicle->hasAirTurret();
        for (const auto& shot:e->outgoing) {
            // The stream is traced every tick, but only a new ammo charge counts as a shot.
            if (shot.kind == AttackKind::FlameStream && shot.pulse > 0) continue;
            ++(shot.hostile ? battle.enemyShots : battle.playerShots);
            if (std::abs(shot.x-target.getX()) > SCREEN_W) continue;
            if (!airTurret && (shot.kind==AttackKind::Bullet || shot.kind==AttackKind::Rocket))
                flash(shot.x,shot.y,-1,e->isFacingRight(),std::atan2(shot.vy,shot.vx));
            if (shot.kind == AttackKind::Grenade || shot.kind == AttackKind::FireBomb)
                cue(SoundCue::GrenadeThrow);
            else if (shot.hostile) cue(SoundCue::EnemyGun);
            else switch (shot.kind) {
            case AttackKind::Bullet:
                cue(airTurret ? SoundCue::FlyerGun :
                    e->isVehicle() || (e==player && player->weaponKind()==1) ? SoundCue::MachineGun : SoundCue::Pistol);
                break;
            case AttackKind::FlameStream:
            case AttackKind::Flame: cue(SoundCue::Flame); break;
            case AttackKind::Beam: cue(SoundCue::Laser); break;
            case AttackKind::Knife: cue(SoundCue::Blade); break;
            default: cue(SoundCue::Rocket); break;
            }
        }
        shots.insert(shots.end(), e->outgoing.begin(), e->outgoing.end());
        e->outgoing.clear();
        if (!target.isActive()) continue;
        if (!target.getBounds().overlaps(e->getBounds())) {e->contactHeld=false;continue;}
        if (e->isEnemy() && !occupied && !e->retreating) {
            if(e->getType()==28 || e->getType()==30)player->transform(e->getType());
            if(!e->contactHeld && player->immunity<=0 && !player->invincible) {
                player->getHealth()=0;player->setActive(false);cue(SoundCue::PlayerDown);
                flash(player->getX()+player->getW()*.5f,float(player->getY()+player->getH()),100);
            }
            e->contactHeld=true;
            continue;
        }
    }
    // Check contact after both the actor and the item have moved, regardless of spawn order.
    if (target.isActive()) collectPickups(*player, occupied, drops);
    resolveAttacks(dt, *level, target, *player, drops);
    for (Entity* drop : drops) add(drop);
}

void EntityManager::collectPickups(PlayerSoldier& player, Vehicle* occupied, std::vector<Entity*>& drops)
{
    const auto body = occupied ? occupied->getBounds() : player.getBounds();
    for (Entity* item : entities) {
        if (!item->isActive()) continue;
        const int type = item->getType();
        if (type!=40 && type!=41 && type!=299 && type!=300) continue;
        // The POW sprite extends beyond its collision box. Allow its visible edges to touch.
        const int reach = type==299 ? 14 : 6;
        const int pad = player.wantsSupplies && (type==299 || type==300) ? BLOCK_SIZE : reach;
        const EntityRect contact{body.x-pad,body.y-4,body.width+2*pad,body.height+8};
        if (!contact.overlaps(item->getBounds())) continue;
        if (type==299) {
            if (item->getIsFree()) continue;
            static_cast<Pow*>(item)->release();
            ++pickups.rescued;
            cue(SoundCue::Rescue);
            auto* reward = new Supply(item->getX(),item->getY(),int(random()%500));
            reward->setPos(item->getX(),item->getY()+item->getH()-reward->getH());
            drops.push_back(reward);
            continue;
        }
        if (type==300) {
            if (occupied && occupied->getType()!=60) {
                const int slot=occupied->missileSlot();
                const int capacity=occupied->getType()==61 ? 4 : 3;
                occupied->missiles[slot]=std::min(capacity,occupied->missiles[slot]+2);
            }
            const bool incendiary = random()%2==0;
            const int amount = (incendiary ? 1 : 3) + int(random()%3);
            player.supply(amount, !player.keepWeapon, item->getFireArm(), incendiary);
            ++pickups.crates;
            if (incendiary || player.getType()==2) pickups.fireBombs += amount;
            else pickups.grenades += amount;
        } else {
            const int food = type==40 ? 3 : 2;
            player.saturation += food;
            pickups.food += food;
        }
        cue(SoundCue::Pickup);
        item->setActive(false);
    }
}

bool EntityManager::hitEnemy(Entity& e, const Attack& a, std::vector<Entity*>& drops)
{
    if (!e.isActive() || e.reserved || e.retreating) return false;
    if (e.isBoss() && static_cast<EnemyVehicle&>(e).braced) return false;
    const int type = e.getType();
    const bool fire = a.kind == AttackKind::FlameStream || a.kind == AttackKind::Flame ||
                      a.kind == AttackKind::FirePool || a.kind == AttackKind::FireBomb;
    const bool blast = a.radius > 0;
    if (e.dormant > 0 && !blast && !fire) return false;
    if (type == 26 && !blast && !fire && !a.piercing && a.kind != AttackKind::Beam &&
        (a.kind == AttackKind::Knife ? e.isFacingRight() == (a.x >= e.getX() + e.getW() * .5f) :
         e.isFacingRight() == (a.vx < 0) && a.vy <= 0)) {
        flash(a.x, a.y, 0);
        cue(SoundCue::Impact);
        return false;
    }
    if (type == 30 && !fire && !blast) { e.dormant = 3; return false; }
    e.wounded = true;
    e.fractionalDamage += a.damage;
    // Avoid delaying a whole point by one tick when fractional hits sum to just under 1.
    int damage = int(e.fractionalDamage + 1e-6f);
    e.fractionalDamage = std::max(0.f, e.fractionalDamage - damage);
    if (a.kind == AttackKind::Beam || (type == 30 && (fire || blast))) damage = e.getHealth();
    const int floor=e.isBoss() && !e.fused ? 15 : 0;
    battle.damageDealt+=std::clamp(damage,0,std::max(0,e.getHealth()-floor));
    e.getHealth() -= damage;
    if (damage > 0 && e.getHealth()>0) cue(SoundCue::EnemyHurt);
    if (e.isBoss() && !e.fused && e.getHealth() <= 15) {
        e.getHealth()=15; e.retreating=true; return false;
    }
    if (e.getHealth() > 0) return false;
    if (type == 29 && !e.phaseTwo) { e.phaseTwo = true; e.getHealth() = 3; return false; }
    e.setActive(false);
    cue(SoundCue::EnemyDown);
    flash(e.getX()+e.getW()*.5f, float(e.getY()+e.getH()), type, e.isFacingRight());
    if (type >= 0 && type < int(kills.size())) ++kills[type];
    if (e.landedPara) ++kills[32];
    switch (type) {
    case 25: score += 50; break;
    case 26: score += 75; break;
    case 30: score += 150; break;
    case 29: score += 200; break;
    default: if (!e.isBoss()) score += 100; break;
    }
    if (e.landedPara) score += 25;
    if (a.kind == AttackKind::Knife) score += 50;
    if (a.airborne) score += 100;
    if (random() % 8 == 0) {
        auto* food = new Turkey(e.getX(),e.getY(),random() % 2 == 0);
        drops.push_back(food);
    }
    return true;
}

void EntityManager::resolveAttacks(float dt, const Level& level, Entity& target, PlayerSoldier& soldier, std::vector<Entity*>& drops)
{
    std::vector<Attack> effects;
    auto harmPlayer = [&](float damage) {
        if (!target.isActive() || soldier.invincible || soldier.immunity > 0) return;
        battle.damageTaken+=std::min(float(std::max(0,target.getHealth())),damage);
        if (auto* vehicle = dynamic_cast<Vehicle*>(&target)) {
            if (vehicle->takeDamage(std::max(1, int(damage)))) {
                vehicle->exitVehicle();
                if (soldier.getType() != 1) { soldier.getHealth() = 0; soldier.setActive(false); }
                else soldier.immunity = 1;
            }
        } else soldier.takeDamage(std::max(1, int(damage)));
        cue(!soldier.isActive() && !target.isActive() ? SoundCue::PlayerDown : SoundCue::PlayerHurt);
    };
    auto within = [](const Attack& a, Entity& e) {
        const auto b = e.getBounds();
        const float dx = a.x - std::clamp(a.x, float(b.x), float(b.x+b.width));
        const float dy = a.y - std::clamp(a.y, float(b.y), float(b.y+b.height));
        return dx*dx + dy*dy <= a.radius*a.radius;
    };
    auto splash = [&](const Attack& a) {
        if (a.hostile) { if (within(a,target)) harmPlayer(a.damage); return; }
        int count = 0;
        for (Entity* e : entities) if (e->isEnemy() && within(a,*e)) count += hitEnemy(*e,a,drops);
        if (count >= 2 && a.kind != AttackKind::FirePool) score += count == 2 ? 200 : 300 + 50*(count-3);
    };
    std::vector<Entity*> burned;
    for (auto& a : shots) {
        a.life -= dt;
        if (a.kind==AttackKind::BeamTrail || a.kind==AttackKind::FlameTrail || a.kind==AttackKind::Burst) continue;
        if (a.kind == AttackKind::FlameStream) {
            // For a stream vx/vy give the full reach, independent of frame time.
            // Stop at solid terrain and burn each target once, even with opposing streams.
            a.damage *= dt;
            const int steps = std::max(1, int(std::ceil(std::hypot(a.vx,a.vy))));
            float endX = a.x, endY = a.y;
            for (int i=0; i<=steps; ++i) {
                const float t = float(i) / steps;
                const float x = a.x + t*a.vx, y = a.y + t*a.vy;
                const char tile = level.getBlock(int(std::floor(x/BLOCK_SIZE)), int(std::floor(y/BLOCK_SIZE)));
                if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE) break;
                endX = x; endY = y;
                const EntityRect point{int(std::floor(x)),int(std::floor(y)),1,1};
                for (Entity* e : entities) {
                    if (!e->isEnemy() || !point.overlaps(e->getBounds()) ||
                        std::find(burned.begin(),burned.end(),e) != burned.end()) continue;
                    burned.push_back(e);
                    hitEnemy(*e,a,drops);
                }
            }
            effects.push_back({AttackKind::FlameTrail,a.x,a.y,endX,endY,0,0,0,false,false,false,a.pulse});
            continue;
        }
        const auto origin=sf::Vector2f(a.x,a.y);
        std::vector<int> pierced;
        if (a.kind == AttackKind::FirePool) {
            // The explosion can carve a crater or ignite in mid-air. Settle the flames on the new floor.
            if (terrain) {
                const int col = int(std::floor(a.x / BLOCK_SIZE));
                a.vy = std::min(MAX_FALL, a.vy + GRAVITY * dt);
                float bottom = std::min(a.y + a.vy * dt, float(level.height * BLOCK_SIZE - 1));
                for (int row=int(std::floor(a.y / BLOCK_SIZE)); row<=int(bottom / BLOCK_SIZE); ++row) {
                    const char block = level.getBlock(col,row);
                    if (block == BLOCK_SOLID || block == BLOCK_INDESTRUCTIBLE) {
                        bottom = row * BLOCK_SIZE - .1f;
                        a.vy = 0;
                        break;
                    }
                }
                a.y = bottom;
            }
            a.pulse -= dt;
            if (a.pulse <= 0) { splash(a); a.pulse += .5f; }
            continue;
        }
        if (a.hostile && soldier.saturation >= 10) {
            auto body = target.getBounds();
            const float dx = body.x + body.width*.5f - a.x, dy = body.y + body.height*.5f - a.y;
            const float dist = std::hypot(dx,dy);
            if (dist > 1 && dist < 180) { a.vx += dt*850*dx/dist; a.vy += dt*850*dy/dist; }
        }
        if (a.kind == AttackKind::Grenade || a.kind == AttackKind::FireBomb) a.vy += GRAVITY*dt;
        if (a.kind == AttackKind::Rocket) a.vy += a.pulse * dt;
        const float travel = a.kind == AttackKind::Beam ? SCREEN_W : std::hypot(a.vx,a.vy)*dt;
        const int steps = std::max(1, int(std::ceil(travel/4)));
        const float t = a.kind == AttackKind::Beam ? SCREEN_W / std::max(1.f,std::hypot(a.vx,a.vy)) : dt;
        bool impact = false;
        for (int n=0; n<steps && !impact; ++n) {
            a.x += a.vx*t/steps; a.y += a.vy*t/steps;
            if (terrain) {
                const char tile = terrain->getCurrentLvl()->getBlock(int(std::floor(a.x/BLOCK_SIZE)), int(std::floor(a.y/BLOCK_SIZE)));
                if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE) {
                    impact = true;
                    if (a.radius <= 0) { flash(a.x,a.y,0); cue(SoundCue::Impact); }
                    break;
                }
            }
            const int reach = a.kind == AttackKind::Knife ? 20 : 2;
            const EntityRect hit{int(a.x)-reach,int(a.y)-reach,2*reach+1,2*reach+1};
            if (a.hostile) {
                for(auto* other:entities) if(other->getType()==91 && other->isActive() && hit.overlaps(other->getBounds())) {
                    static_cast<Wingman*>(other)->hit(a.damage);impact=true;break;
                }
                if (!impact && target.isActive() && hit.overlaps(target.getBounds())) { if (a.radius <= 0) harmPlayer(a.damage); impact = true; }
            } else for (Entity* e : entities) {
                if (!e->isActive() || !e->isEnemy() || e->reserved || e->retreating || (e->dormant > 0 && a.radius <= 0 && a.kind != AttackKind::Flame) || !hit.overlaps(e->getBounds())) continue;
                if(a.kind==AttackKind::Beam && std::find(pierced.begin(),pierced.end(),e->entityId)!=pierced.end())continue;
                if (a.radius <= 0) hitEnemy(*e,a,drops);
                if(a.kind==AttackKind::Beam){pierced.push_back(e->entityId);continue;}
                impact = true; break;
            }
        }
        if (impact || a.life <= 0) {
            if (a.radius > 0) {
                splash(a);
                cue(SoundCue::Explosion);
                effects.push_back({AttackKind::Burst,a.x,a.y,0,0,0,a.radius,.44f});
                if (terrain) terrain->destroyBlocks(int(std::floor(a.x/BLOCK_SIZE)),int(std::floor(a.y/BLOCK_SIZE)),std::max(1,int(a.radius/BLOCK_SIZE)));
                if (a.kind == AttackKind::FireBomb) effects.push_back({AttackKind::FirePool,a.x,a.y,0,0,1,3.f*BLOCK_SIZE,10,a.hostile});
            }
            a.life = 0;
        }
        if(a.kind==AttackKind::Beam) effects.push_back({AttackKind::BeamTrail,origin.x,origin.y,a.x,a.y,0,0,.08f,a.hostile});
        if (a.kind == AttackKind::Knife || a.kind == AttackKind::Beam) a.life = 0;
    }
    std::erase_if(shots, [](const Attack& a){return a.life <= 0;});
    shots.insert(shots.end(),effects.begin(),effects.end());
}

void EntityManager::renderShots(int cx, int cy) const
{
    if (!Renderer::window) return;
    for (const auto& fx : flashes) {
        const float x = fx.x-cx, y = fx.y-cy;
        if (x < -80 || x > SCREEN_W+80) continue;
        if (fx.kind==-1) {
            if (fx.age>=.065f) continue;
            const float length=16.f*(1.f-fx.age/.065f);
            sf::Vector2f tip(std::cos(fx.direction),std::sin(fx.direction));
            sf::Vector2f base(x,y), side(-tip.y*4.f,tip.x*4.f);
            sf::Vertex flare[]={{base,sf::Color::White},{base+tip*3.f+side,sf::Color(255,183,65)},
                {base+tip*length,sf::Color(255,237,167)},{base+tip*3.f-side,sf::Color(255,183,65)}};
            Renderer::window->draw(flare,4,sf::TriangleFan);
            continue;
        }
        if (fx.kind == 30) {
            Mummy::drawRemains(x, y, fx.right, true, fx.age / .72f);
            continue;
        }
        if (fx.kind == 33 || fx.kind == 34)
            FactoryRobot::drawFrame(fx.kind,12,std::min(2,int(fx.age*9)),x,y,fx.right);
        const int count = fx.kind ? 8 : 4;
        sf::VertexArray sparks(sf::Lines);
        for (int i=0; i<count; ++i) {
            float angle = (i+.5f)*float(PI)/count;
            sf::Vector2f v(std::cos(angle)*105.f,-std::sin(angle)*120.f);
            sf::Vector2f tail(x, y-(fx.kind ? 18.f : 0.f)+fx.age*fx.age*150.f);
            auto head = tail + v*fx.age;
            sf::Uint8 opacity=sf::Uint8(240*(1-fx.age/.33f));
            sparks.append({head-v*.035f,sf::Color(244,123,57,opacity)});
            sparks.append({head,sf::Color(255,230,161,opacity)});
        }
        Renderer::window->draw(sparks);
    }
    for (const auto& a : shots) {
        if (a.kind == AttackKind::FlameTrail) {
            const sf::Vector2f start(a.x-cx, a.y-cy), span(a.vx-a.x, a.vy-a.y);
            const float length = std::hypot(span.x,span.y);
            if (length < 1) continue;
            const sf::Vector2f normal(-span.y/length,span.x/length);
            // Taper the hot core and the outer flame at the actual collision point.
            const sf::Color colors[] = {{255,77,10,140}, {255,149,24,228}, {255,246,159}};
            for (int layer=0; layer<3; ++layer) {
                sf::Vertex strip[34];
                for (int i=0; i<=16; ++i) {
                    const float t = i/16.f;
                    const float phase = t*15.f + a.pulse*36.f;
                    const float envelope = (2.5f + 13.f*t) * std::min(1.f, (1.f-t)*4.f);
                    const float width = envelope * (1.f-.32f*layer) * (1.f+.2f*std::sin(phase*2+layer));
                    const auto center = start + span*t + normal*(envelope*.22f*std::sin(phase));
                    strip[2*i]   = {center + normal*width, colors[layer]};
                    strip[2*i+1] = {center - normal*width, colors[layer]};
                }
                Renderer::window->draw(strip,34,sf::TriangleStrip);
            }
            continue;
        }
        if(a.kind==AttackKind::BeamTrail) {
            const sf::Color c=a.hostile?sf::Color(255,90,127):sf::Color(119,245,255);
            auto from=sf::Vector2f(a.x-cx,a.y-cy),to=sf::Vector2f(a.vx-cx,a.vy-cy);
            const sf::Vertex beam[]={{from+sf::Vector2f(0,-2),c},{to+sf::Vector2f(0,-2),c},{from+sf::Vector2f(0,2),sf::Color::White},{to+sf::Vector2f(0,2),c}};
            Renderer::window->draw(beam,4,sf::TriangleStrip);continue;
        }
        if (a.kind == AttackKind::Grenade || a.kind == AttackKind::FireBomb) {
            const bool incendiary = a.kind == AttackKind::FireBomb;
            sf::Sprite bomb(gameTexture("Sprites/grenade-effects.png"), {incendiary ? 56 : 0,96,56,48});
            bomb.setOrigin(28,24);
            bomb.setScale(.72f,.83f);
            bomb.setPosition(a.x-cx,a.y-cy);
            bomb.setRotation((a.vx < 0 ? -1.f : 1.f) * (3.f-a.life) * 430.f);
            Renderer::window->draw(bomb);
            continue;
        }
        if (a.kind == AttackKind::Burst) {
            const float phase = std::clamp(1.f - a.life/.44f,0.f,1.f);
            const int frame = std::min(14,int(phase*15));
            sf::Sprite burst(gameTexture("Sprites/grenade-effects.png"), {(frame%8)*56,(frame/8)*48,56,48});
            burst.setOrigin(28,24);
            const float scale = a.radius*(.55f+phase*.7f)/22.f;
            burst.setScale(scale,scale);
            burst.setPosition(a.x-cx,a.y-cy-phase*a.radius*.3f);
            burst.setColor({255, sf::Uint8(201+54*phase), sf::Uint8(139+116*phase), 255});
            Renderer::window->draw(burst);
            for (int i=0; i<7 && phase<.8f; ++i) {
                const float angle = (i+.4f)*float(2*PI)/7;
                const float travel = a.radius*phase*(1.f+.15f*(i%3));
                sf::RectangleShape ember({4.f*(1.f-phase)+1,2.f});
                ember.setRotation(angle*float(180./PI));
                ember.setPosition(a.x-cx+std::cos(angle)*travel,a.y-cy+std::sin(angle)*travel+phase*phase*16);
                ember.setFillColor({255,sf::Uint8(220-95*phase),86,sf::Uint8(255*(1-phase))});
                Renderer::window->draw(ember);
            }
            if (phase < .4f) {
                sf::CircleShape shock(std::max(1.f, a.radius*phase*2.5f),24);
                shock.setOrigin(shock.getRadius(),shock.getRadius());
                shock.setPosition(a.x-cx,a.y-cy);
                shock.setFillColor(sf::Color::Transparent);
                shock.setOutlineThickness(2);
                shock.setOutlineColor({255,192,91,sf::Uint8(210*(1-phase/.4f))});
                Renderer::window->draw(shock);
            }
            continue;
        }
        if (a.kind == AttackKind::FirePool) {
            const float fade = std::clamp(a.life*3.f,0.f,1.f);
            for (int i=-3; i<=3; ++i) {
                const int frame = (int((10.f-a.life)*10.f) + (i+3)*3) % 4;
                sf::Sprite flame(gameTexture("Sprites/grenade-effects.png"), {(2+frame)*56,96,56,48});
                flame.setOrigin(28,48);
                flame.setPosition(a.x-cx + i*a.radius*.27f, a.y-cy);
                flame.setScale(.72f,(.94f-.11f*std::abs(i))*fade);
                flame.setColor({255,224,169,sf::Uint8(255*fade)});
                Renderer::window->draw(flame);
            }
            continue;
        }
        int w=9,h=3;
        sf::Color color = a.hostile ? sf::Color(255,102,89) : sf::Color(255,231,135);
        if (a.kind == AttackKind::Flame) { w=h=12; color=sf::Color(255,136,29); }
        else if (a.radius > 0) { w=12; h=6; }
        if (a.vx != 0 || a.vy != 0) {
            sf::RectangleShape tracer({float(w),float(h)});
            tracer.setOrigin(w*.5f,h*.5f); tracer.setPosition(a.x-cx,a.y-cy);
            tracer.setRotation(std::atan2(a.vy,a.vx)*float(180./PI));
            tracer.setFillColor(color); Renderer::window->draw(tracer);
        } else Renderer::drawRect(int(a.x)-cx-w/2,int(a.y)-cy-h/2,w,h,color);
    }
}
