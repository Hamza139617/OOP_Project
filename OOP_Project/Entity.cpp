#include"Entity.h"
#include "CombatPolicy.h"
#include <cstdlib>
#include<iostream>
#include "Collectible.h"
#include "InteractableObject.h"
#include "Renderer.h"
#include "Wingman.h"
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
	remainderX += velocityX * dt;
	remainderY += velocityY * dt;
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

void EntityManager::update(float dt, const Level* level)
{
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
    std::vector<Entity*> drops;
    int ignored=0;
    for(auto* e:entities)if(e->isActive() && e->reserved)++ignored;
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
                    if(!rally && e->reservedTime>0)continue;
                    e->reserved=false;e->seen=false;
                    e->placeOnTerrain(*level,target.getX()+(target.isFacingRight()?-1:1)*(420+int(random()%150)));
                    if(e->grudge){e->getHealth()+=2;e->attackWait=.4f;}
                }
                if(onscreen)e->seen=true;
            }
            if (!target.isActive() || separation>SCREEN_W+160) continue;
            if(enemyNet){
                e->neuralControl=true;
                if((e->decisionWait-=dt)<=0){
                    e->intent=enemyNet->activate(combat::enemyView(*e,target,*level,shots));
                    e->decisionWait=.1f;
                }
                e->moveTowardPlayer(target.getX());
                if(std::abs(e->intent[neat::Turn])>.15f)e->setFacing(e->intent[neat::Turn]>0);
                if(e->intent[neat::Jump]>.25f && e->isOnGround())e->addVel(0,JUMP_FORCE);
                if(e->intent[neat::Shoot]>.25f)e->attackAt(target,dt);
                else e->attackWait=std::max(0.f,e->attackWait-dt);
            } else {
            if((e->pursuitTime-=dt)<=0){
                e->pursuitTime=.55f+float(random()%140)/100.f;
                e->pursuitOffset=e->grudge?0:int(random()%141)-70;
                e->pace=e->grudge?1.35f:.70f+float(random()%66)/100.f;
                if(e->isOnGround() && e->wounded && random()%4==0)e->addVel(0,JUMP_FORCE*.75f);
            }
            e->moveTowardPlayer(target.getX()+e->pursuitOffset);
            e->attackAt(target, dt);
            }
        }
        e->update(dt);
        if(!e->outgoing.empty())++shotSerial;
        for(const auto& shot:e->outgoing)++(shot.hostile?battle.enemyShots:battle.playerShots);
        shots.insert(shots.end(), e->outgoing.begin(), e->outgoing.end());
        e->outgoing.clear();
        if (!target.isActive()) continue;
        if (!target.getBounds().overlaps(e->getBounds())) {e->contactHeld=false;continue;}
        if (e->isEnemy() && !occupied && !e->retreating) {
            if(e->getType()==28 || e->getType()==30)player->transform(e->getType());
            if(!e->contactHeld && player->immunity<=0 && !player->invincible) {
                player->getHealth()=0;player->setActive(false);
            }
            e->contactHeld=true;
            continue;
        }
        if (e->isEnemy() && (e->getType() == 28 || e->getType() == 30)) {
            if (!occupied) player->transform(e->getType());
            if (e->contactWait == 0) { if (!occupied) player->takeDamage(5); e->contactWait = 1.1f; }
        } else if (!occupied && (e->getType() == 40 || e->getType() == 41)) {
            player->saturation += e->getType() == 40 ? 3 : 2; e->setActive(false);
        } else if (!occupied && e->getType() == 299 && player->wantsSupplies && !e->getIsFree()) {
            e->getIsFree() = true;
            drops.push_back(new Supply(e->getX(), e->getY(), int(random() % 500)));
        } else if (!occupied && e->getType() == 300 && player->wantsSupplies) {
            const bool incendiary=random()%2==0;
            player->supply((incendiary?1:3)+int(random()%3), !player->keepWeapon, e->getFireArm(),incendiary);
            e->setActive(false);
        }
    }
    resolveAttacks(dt, target, *player, drops);
    for (Entity* drop : drops) add(drop);
}

bool EntityManager::hitEnemy(Entity& e, const Attack& a, std::vector<Entity*>& drops)
{
    if (!e.isActive() || e.reserved || e.retreating) return false;
    if (e.isBoss() && static_cast<EnemyVehicle&>(e).braced) return false;
    const int type = e.getType();
    const bool fire = a.kind == AttackKind::Flame || a.kind == AttackKind::FirePool || a.kind == AttackKind::FireBomb;
    const bool blast = a.radius > 0;
    if (e.dormant > 0 && !blast && !fire) return false;
    if (type == 26 && !blast && !fire && !a.piercing && a.kind != AttackKind::Beam &&
        (a.kind == AttackKind::Knife || (e.isFacingRight() == (a.vx < 0) && a.vy <= 0))) return false;
    e.wounded = true;
    if (type == 30 && !fire && !blast) { e.dormant = 3; return false; }
    e.fractionalDamage += a.damage;
    int damage = int(e.fractionalDamage);
    e.fractionalDamage -= damage;
    if (a.kind == AttackKind::Beam || (type == 30 && fire)) damage = e.getHealth();
    const int floor=e.isBoss() && !e.fused ? 15 : 0;
    battle.damageDealt+=std::clamp(damage,0,std::max(0,e.getHealth()-floor));
    e.getHealth() -= damage;
    if (e.isBoss() && !e.fused && e.getHealth() <= 15) {
        e.getHealth()=15; e.retreating=true; return false;
    }
    if (e.getHealth() > 0) return false;
    if (type == 29 && !e.phaseTwo) { e.phaseTwo = true; e.getHealth() = 3; return false; }
    e.setActive(false);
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

void EntityManager::resolveAttacks(float dt, Entity& target, PlayerSoldier& soldier, std::vector<Entity*>& drops)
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
    for (auto& a : shots) {
        a.life -= dt;
        if (a.kind==AttackKind::BeamTrail || a.kind==AttackKind::Burst)continue;
        const auto origin=sf::Vector2f(a.x,a.y);
        std::vector<int> pierced;
        if (a.kind == AttackKind::FirePool) {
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
                if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE) { impact = true; break; }
            }
            const int reach = a.kind == AttackKind::Knife ? 20 : 2;
            const EntityRect hit{int(a.x)-reach,int(a.y)-reach,2*reach+1,2*reach+1};
            if (a.hostile) {
                for(auto* other:entities) if(other->getType()==91 && other->isActive() && hit.overlaps(other->getBounds())) {
                    static_cast<Wingman*>(other)->hit(a.damage);impact=true;break;
                }
                if (!impact && target.isActive() && hit.overlaps(target.getBounds())) { if (a.radius <= 0) harmPlayer(a.damage); impact = true; }
            } else for (Entity* e : entities) {
                if (!e->isActive() || !e->isEnemy() || e->dormant > 0 || !hit.overlaps(e->getBounds())) continue;
                if(a.kind==AttackKind::Beam && std::find(pierced.begin(),pierced.end(),e->entityId)!=pierced.end())continue;
                if (a.radius <= 0) hitEnemy(*e,a,drops);
                if(a.kind==AttackKind::Beam){pierced.push_back(e->entityId);continue;}
                impact = true; break;
            }
        }
        if (impact || a.life <= 0) {
            if (a.radius > 0) {
                splash(a);
                ++blastSerial;
                effects.push_back({AttackKind::Burst,a.x,a.y,0,0,0,a.radius,.25f});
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
    for (const auto& a : shots) {
        if(!Renderer::window)return;
        if(a.kind==AttackKind::BeamTrail) {
            const sf::Color c=a.hostile?sf::Color(255,90,127):sf::Color(119,245,255);
            auto from=sf::Vector2f(a.x-cx,a.y-cy),to=sf::Vector2f(a.vx-cx,a.vy-cy);
            const sf::Vertex beam[]={{from+sf::Vector2f(0,-2),c},{to+sf::Vector2f(0,-2),c},{from+sf::Vector2f(0,2),sf::Color::White},{to+sf::Vector2f(0,2),c}};
            Renderer::window->draw(beam,4,sf::TriangleStrip);continue;
        }
        if(a.kind==AttackKind::Burst){
            float phase=std::clamp(1.f-a.life/.25f,0.f,1.f);float radius=std::max(3.f,a.radius*(.25f+.75f*phase));
            sf::CircleShape ring(radius,24);ring.setOrigin(radius,radius);ring.setPosition(a.x-cx,a.y-cy);
            ring.setFillColor({253,151,58,sf::Uint8(112*(1-phase))});ring.setOutlineColor({255,218,130,sf::Uint8(220*(1-phase))});ring.setOutlineThickness(3*(1-phase));Renderer::window->draw(ring);continue;
        }
        int w=9,h=3;
        sf::Color color = a.hostile ? sf::Color(255,102,89) : sf::Color(255,231,135);
        if (a.kind == AttackKind::FirePool) { w=int(2*a.radius); h=12; color=sf::Color(250,99,28,182); }
        else if (a.kind == AttackKind::Flame || a.kind == AttackKind::FireBomb) { w=h=12; color=sf::Color(255,136,29); }
        else if (a.radius > 0) { w=12; h=6; }
        if (a.vx != 0 || a.vy != 0) {
            sf::RectangleShape tracer({float(w),float(h)});
            tracer.setOrigin(w*.5f,h*.5f); tracer.setPosition(a.x-cx,a.y-cy);
            tracer.setRotation(std::atan2(a.vy,a.vx)*float(180./PI));
            tracer.setFillColor(color); Renderer::window->draw(tracer);
        } else Renderer::drawRect(int(a.x)-cx-w/2,int(a.y)-cy-h/2,w,h,color);
    }
}
