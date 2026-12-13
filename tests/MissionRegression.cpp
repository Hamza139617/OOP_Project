// Link this scenario executable with the game's Debug x64 objects, excluding Source.obj.
#include "Game.h"
#include "Collectible.h"
#include "InteractableObject.h"
#include "Enemy.h"
#include "Renderer.h"
#include "Wingman.h"
#include "MissionDisplay.h"
#include "GameTextures.h"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{
constexpr float tick = 1.f / 60.f;
void require(bool ok, const char *msg)
{
    if (!ok)
        throw std::runtime_error(msg);
    std::cout << "PASS " << msg << '\n';
}
void capture(sf::RenderWindow &window, const std::filesystem::path &file)
{
    sf::Texture pixels;
    pixels.create(SCREEN_W, SCREEN_H);
    pixels.update(window);
    if (!pixels.copyToImage().saveToFile(file.string()))
        throw std::runtime_error("capture failed");
    window.display();
}
} // namespace

struct MissionScenarios
{
    static void pickupsAndFire(sf::RenderWindow& window, const std::filesystem::path& results)
    {
        PlayState game(SURVIVAL,true,nullptr,nullptr,NORMAL,113);
        auto& em = *game.entityManager;
        auto& level = *game.levelManager->getCurrentLvl();
        for (auto* e : em.actors()) if (!e->isPlayer()) e->setActive(false);
        em.cleanup(game.playableCharacter);
        for (int x=0; x<level.width; ++x)
            for (int y=0; y<level.height-1; ++y)
                level.setBlock(x,y,y>=25 ? BLOCK_SOLID : BLOCK_AIR);
        auto advance = [&](int n) { while (n-- > 0) em.update(tick,&level); };
        auto add = [&](Entity* e, int x) { e->placeOnTerrain(level,x); em.add(e); };
        auto* target = new FactoryRobot(false);
        target->attackWait=60;
        target->setHealth(100);
        add(target,420);
        for (int i=0; i<4; ++i) {
            auto* hero=game.playableCharacter;
            hero->placeOnTerrain(level,240);
            hero->setFacing(true);
            const int before = target->getHealth();
            sf::Event event{};
            event.key.code=sf::Keyboard::X;
            event.type=sf::Event::KeyPressed; game.handleEvent(event);
            event.type=sf::Event::KeyReleased; game.handleEvent(event);
            game.handleInput(window,tick);
            advance(10);
            require(hero->getType()==i && target->getHealth()==before-3,
                    "a quick X tap after switching soldiers hits the target for three HP");
            for (int frame=0; frame<60; ++frame) {
                hero->applyControls(0,false,true,false,false);
                advance(1);
            }
            require(target->getHealth()<=before-12,"held pistol fire continues for the selected soldier");
            em.clearShots();
            add(new Supply(0,0,0),hero->getX());
            advance(1);
            require(hero->weaponKind()==1 && hero->getAmmo()==(i==3 ? 150 : 100) &&
                    em.soundEvents[size_t(SoundCue::Pickup)],"walking over a crate equips the HMG with character-specific ammo");
            const int stock = hero->getAmmo();
            for (int frame=0; frame<30; ++frame) {
                hero->applyControls(0,false,true,false,false);
                advance(1);
            }
            require(hero->getAmmo()<stock,"each soldier can fire a collected gun");
            em.clearShots();
            game.switchSoldier();
        }
        auto* hero = game.playableCharacter;
        hero->placeOnTerrain(level,2200);
        auto* prisoner = new Pow;
        add(prisoner,2250);
        add(new Turkey(0,0),2250);
        add(new Turkey(0,0,true),2250);
        advance(1);
        require(!prisoner->getIsFree() && hero->saturation==0,"items outside contact range remain available");
        hero->applyControls(1,false,false,false,false);
        advance(7);
        hero->applyControls(0,false,false,false,false);
        advance(1);
        require(hero->saturation==5 && prisoner->getIsFree() && prisoner->isActive() && prisoner->getX()>2250,
                "touch collects turkey and fruit and frees a running prisoner beyond x=2000 without a key");
        int rewards=0;
        for (auto* e : em.actors()) if (e->getType()==300 && e->getX()>2000) {
            ++rewards;
            require(!e->isActive(),"the rescue crate is collected on contact");
        }
        require(rewards==1,"a prisoner only drops one crate");
        advance(20);
        window.clear({63,81,100}); em.render(1880,0); capture(window,results/"pow-rescue.png");
        advance(110);
        require(!prisoner->isActive() && hero->saturation==5,"the prisoner leaves and consumed food cannot be collected again");

        hero->extraControls(false,false,false,false,true);
        const int kind = hero->weaponKind(), ammo = hero->getAmmo();
        add(new Supply(0,0,0),hero->getX());
        advance(1);
        require(hero->weaponKind()==kind && hero->getAmmo()==ammo+100,"holding Q refills the current gun without replacing it");
        hero->extraControls(false,false,false,false,false);
        hero->equipKind(0);
        hero->applyControls(0,false,true,false,false);
        add(new Supply(0,0,155),hero->getX());
        advance(1);
        for (int i=0;i<20;++i) {
            hero->applyControls(0,false,true,false,false);
            advance(1);
        }
        require(hero->weaponKind()==2 && hero->getAmmo()==4,"holding X during a launcher pickup fires the first rocket");
        advance(130);
        hero->applyControls(0,false,true,false,false);
        require(hero->outgoing.empty(),"a launcher still requires another press for a second rocket");
        hero->ammoField()=0;
        hero->applyControls(0,false,true,false,false);
        require(hero->weaponKind()==0 && hero->outgoing.size()==1 && hero->outgoing.front().kind==AttackKind::Bullet,
                "an empty launcher falls back to pistol fire without a trigger lock");
        advance(1);
        auto* tank = new MetalSlug;
        add(tank,hero->getX());
        require(tank->tryEnter(*hero),"pilot boards a vehicle for contact collection");
        add(new Turkey(0,0,true),tank->getX());
        add(new Supply(0,0,455),tank->getX());
        auto* second = new Pow;
        add(second,tank->getX());
        advance(1);
        require(hero->saturation==7 && hero->weaponKind()==4 && second->getIsFree(),
                "a vehicle collects food and supplies for its pilot and frees a prisoner");
        advance(1); // Collect the second rescue reward before changing pilots.
        tank->exitVehicle();
        game.switchSoldier();
        auto* tarma = dynamic_cast<Tarma*>(game.playableCharacter);
        require(tarma && tarma->weaponKind()==1,"switching back to Tarma restores his own gun");
        tarma->grantArsenal();
        tarma->equipKind(2);
        tarma->usePower();
        tarma->cooldown=1.5f;
        tank->setFacing(true);
        require(tank->tryEnter(*tarma),"Tarma boards the tank while his handheld gun reloads");
        tank->rotateAim(270);
        tank->applyPilotControls(0,0,true,false);
        require(tank->outgoing.size()==1 && tank->outgoing.front().vy>0,"Tarma fires the rotated tank gun");
        advance(135);
        tank->exitVehicle();
        em.clearShots();
        require(tarma->cooldown==0 && tarma->aim==0 && tarma->isFacingRight() && tarma->isActive(),
                "Tarma exits with a ready gun aimed forward, independent of turret rotation");
        for (int x=132; x<170; ++x) level.setBlock(x,25,BLOCK_INDESTRUCTIBLE);
        auto* dummy = new FactoryRobot(false);
        dummy->setHealth(100);
        dummy->attackWait=60;
        add(dummy,tarma->getX()+tarma->getW()+44);
        auto shoot = [&](int gun) {
            advance(135);
            tarma->equipKind(gun);
            tarma->applyControls(0,false,false,false,false);
            tarma->applyControls(0,false,true,false,false);
            advance(1);
            if (gun==0) {
                window.clear({63,81,100}); em.render(1900,0); capture(window,results/"tarma-firing.png");
            }
            advance(6);
        };
        tarma->equipKind(0);
        tarma->applyControls(0,false,true,false,false);
        advance(4);
        require(dummy->getHealth()==97,"Tarma hits an enemy immediately after exiting the tank");
        for (int i=0; i<4; ++i) game.switchSoldier();
        require(game.playableCharacter==tarma,"Tarma can return to the field after a full roster cycle");
        shoot(0); require(dummy->getHealth()==94,"Tarma fires the pistol after switching back");
        shoot(1); require(dummy->getHealth()==91,"Tarma hits with the heavy machine gun");
        shoot(2); require(dummy->getHealth()==86,"Tarma hits with the rocket launcher");
        advance(135);
        tarma->equipKind(3);
        for (int i=0; i<60; ++i) {
            tarma->applyControls(0,false,true,false,false);
            advance(1);
        }
        require(dummy->getHealth()==84,"Tarma hits with the flame shot");
        shoot(4); require(!dummy->isActive(),"Tarma finishes the target with the laser");
    }

    static void combatOpenings(sf::RenderWindow& window, const std::filesystem::path& results)
    {
        LevelManager ground;
        ground.init(SURVIVAL, 42);
        ground.loadLvl(0);
        Level& level = *ground.getCurrentLvl();
        auto resetGround = [&] {
            for (int x=0; x<90; ++x)
                for (int y=0; y<level.height-1; ++y)
                    level.setBlock(x,y,y>=25 ? BLOCK_SOLID : BLOCK_AIR);
        };
        auto checkStream = [&](PlayerSoldier* hero, int hz, bool neural) {
            resetGround();
            EntityManager arena;
            arena.useTerrain(&ground);
            if (neural) {
                // A constant jump command must not lift a fixed turret out of the stream.
                neat::Genome jumper;
                for (int i=0; i<=neat::SensorCount+neat::ActionCount; ++i) jumper.nodes.push_back(i);
                jumper.genes.push_back({0,neat::SensorCount,neat::SensorCount+1+neat::Jump,2.f,true});
                arena.useOpponent(jumper);
            }
            hero->placeOnTerrain(level,240);
            hero->setFacing(true);
            hero->grantArsenal();
            hero->equipKind(3);
            arena.add(hero);
            const int muzzle = hero->getX()+hero->getW();
            auto addTarget = [&](int gap) {
                auto* robot = new FactoryRobot(false);
                robot->placeOnTerrain(level,muzzle+gap);
                robot->setHealth(100);
                robot->attackWait = 60;
                arena.add(robot);
                return robot;
            };
            auto* front = addTarget(5);
            auto* rear = addTarget(45);
            auto* outside = addTarget(5*BLOCK_SIZE+1);
            auto fireFor = [&](int frames, bool held) {
                for (int i=0; i<frames; ++i) {
                    hero->applyControls(0,false,held,false,false);
                    arena.update(1.f/hz,&level);
                    if (!front->isOnGround() || !rear->isOnGround())
                        throw std::runtime_error("stationary turret jumped when wounded");
                }
            };
            const int ammo = hero->getAmmo();
            fireFor(5*hz,true);
            if (neural) require(rear->intent[neat::Jump]>.25f,"fixed turret stays grounded under NEAT jump commands");
            require(front->getHealth()==90 && rear->getHealth()==90 && outside->getHealth()==100 &&
                    arena.battle.damageDealt==20, "five seconds of flame deals 10 HP to both targets within five blocks");
            require(arena.battle.playerShots==ammo-hero->getAmmo() && hero->getAmmo()>0,
                    "stream counts shots by ammo charge, not by frame");
            if (hero->getType()==0) {
                window.clear({64,80,95}); arena.render(0,0); capture(window,results/"flame-stream.png");
            }
            fireFor(hz,false);
            require(front->getHealth()==90 && rear->getHealth()==90 && arena.projectiles().empty(),
                    "releasing the trigger stops flame damage and clears the trail");
            front->setSize(12,52);
            for (int y=18; y<25; ++y) level.setBlock(muzzle/BLOCK_SIZE+2,y,BLOCK_SOLID);
            fireFor(hz,true);
            require(front->getHealth()==88 && rear->getHealth()==90,
                    "flame burns the nearer target and stops at a solid wall");
        };
        checkStream(new Marco,60,false);
        checkStream(new Tarma,30,true);
        checkStream(new Eri,120,false);
        checkStream(new Fiolina,60,true);

        const auto& taraTexture = gameTexture("Sprites/4x upscaled/flyingTara.png");
        const auto aircraftPixels = taraTexture.copyToImage();
        unsigned transparent=0, airframe=0;
        for (unsigned y=0;y<aircraftPixels.getSize().y;++y)
            for (unsigned x=0;x<aircraftPixels.getSize().x;++x) {
                auto pixel=aircraftPixels.getPixel(x,y);
                if (pixel.a==0) ++transparent;
                else { ++airframe; if (pixel==sf::Color(153,217,234)) throw std::runtime_error("opaque Tara matte"); }
            }
        require(transparent>18000 && airframe>25000,"shared aircraft sprite has a transparent sky and intact airframe");
        FlyingTara tara; Hairbuster boss;
        tara.setPos(240,200); boss.setPos(450,190);
        window.clear({77,53,90}); tara.render(0,0);boss.render(0,0);
        capture(window,results/"transparent-aircraft.png");

        resetGround();
        EntityManager blasts;
        blasts.useTerrain(&ground);
        auto* thrower=new Marco; thrower->placeOnTerrain(level,500); thrower->setFacing(true);
        blasts.add(thrower);
        std::array<FactoryRobot*,3> dummies{};
        const int positions[]={692,725,802};
        for(int i=0;i<3;++i) {
            dummies[i]=new FactoryRobot(false);
            dummies[i]->placeOnTerrain(level,positions[i]);
            dummies[i]->attackWait=60;
            blasts.add(dummies[i]);
        }
        int stock=thrower->selectedGrenades();
        thrower->throwGrenade(); thrower->throwGrenade();
        require(thrower->selectedGrenades()==stock-1 && thrower->outgoing.size()==1,
                "one grenade leaves the inventory per throw, including repeated input during cooldown");
        blasts.update(tick,&level);
        require(blasts.soundEvents[size_t(SoundCue::GrenadeThrow)] &&
                !blasts.soundEvents[size_t(SoundCue::Rocket)],"grenade release plays its own sound");
        const float startY=blasts.projectiles().front().y;
        for(int i=0;i<14;++i) blasts.update(tick,&level);
        require(blasts.projectiles().front().y<startY,"hand grenade climbs before dropping");
        window.clear({64,80,95}); blasts.render(0,0); capture(window,results/"grenade-flight.png");
        bool exploded=false;
        for(int i=0;i<100 && !exploded;++i) {
            blasts.update(tick,&level);
            exploded=blasts.soundEvents[size_t(SoundCue::Explosion)];
        }
        require(exploded && dummies[0]->getHealth()==1 && dummies[1]->getHealth()==1 && dummies[2]->getHealth()==6,
                "impact deals five splash damage inside three tiles and spares the farther target");
        for(int i=0;i<6;++i) blasts.update(tick,&level);
        window.clear({64,80,95});blasts.render(0,0);capture(window,results/"grenade-blast.png");

        resetGround();
        EntityManager fires; fires.useTerrain(&ground);
        auto* eri=new Eri; eri->placeOnTerrain(level,400);eri->setFacing(true);fires.add(eri);
        eri->throwGrenade();
        for(int i=0;i<120;++i) fires.update(tick,&level);
        auto pool=std::find_if(fires.projectiles().begin(),fires.projectiles().end(),
                                [](const Attack& a){return a.kind==AttackKind::FirePool;});
        require(pool!=fires.projectiles().end() && pool->radius==3*BLOCK_SIZE && pool->y>=25*BLOCK_SIZE &&
                (level.getBlock(int(pool->x)/BLOCK_SIZE,int(pool->y+1)/BLOCK_SIZE)==BLOCK_SOLID ||
                 level.getBlock(int(pool->x)/BLOCK_SIZE,int(pool->y+1)/BLOCK_SIZE)==BLOCK_INDESTRUCTIBLE),
                "incendiary pool settles onto the excavated floor");
        window.clear({64,80,95});fires.render(0,0);capture(window,results/"grenade-fire.png");
        auto* late=new FactoryRobot(false);
        late->placeOnTerrain(level,int(pool->x)-late->getW()/2);fires.add(late);
        for(int i=0;i<36;++i)fires.update(tick,&level);
        require(late->getHealth()<6,"an enemy entering lingering flames takes damage");
        for(int i=0;i<600;++i)fires.update(tick,&level);
        require(std::none_of(fires.projectiles().begin(),fires.projectiles().end(),
                            [](const Attack& a){return a.kind==AttackKind::FirePool;}),"fire expires after ten seconds");
        MetalSlug tank; Eri driver; tank.tryEnter(driver);driver.usePower();
        const int before=driver.selectedGrenades();tank.launchMissile();
        require(driver.selectedGrenades()==before-1 && tank.outgoing.size()==2 &&
                tank.outgoing[0].kind==AttackKind::FireBomb && tank.outgoing[0].radius==4.5f*BLOCK_SIZE &&
                tank.outgoing[1].vx!=tank.outgoing[0].vx,"Eri's tank launches her powered double fire bomb for one charge");

        EntityManager rebels; rebels.useTerrain(&ground);
        auto* scout = new Marco; auto* grenadier = new Grenadier;
        scout->placeOnTerrain(level,320); grenadier->placeOnTerrain(level,500);
        grenadier->attackWait=0; rebels.add(scout); rebels.add(grenadier);
        rebels.update(tick,&level);
        require(rebels.projectiles().size()==1 && rebels.projectiles()[0].kind==AttackKind::Grenade &&
                rebels.projectiles()[0].hostile && rebels.projectiles()[0].vy<0 &&
                rebels.soundEvents[size_t(SoundCue::GrenadeThrow)],"rebel grenadier lobs a hostile grenade with a throw cue");

        auto intervals = [&](unsigned seed){
            std::minstd_rand random(seed); shieldedSoldier unit; Marco target;
            unit.setPos(700,320); target.setPos(500,314);
            std::vector<int> openings;
            bool open=false;
            for(int frame=0;frame<1300;++frame) {
                const bool next=unit.reloadShield(target,tick,random);
                if(next && !open) openings.push_back(frame);
                open=next;
            }
            return openings;
        };
        const auto pattern=intervals(52);
        require(pattern.size()>3 && pattern==intervals(52) && pattern!=intervals(1141) &&
                pattern[1]-pattern[0]!=pattern[2]-pattern[1],"shield turns vary between encounters and replay with the same seed");
        for (bool flame : {false,true}) {
            resetGround();
            EntityManager fight;
            fight.useTerrain(&ground);
            auto* hero = new Marco;
            auto* mummy = new Mummy;
            hero->placeOnTerrain(level, 500);
            mummy->placeOnTerrain(level, 710);
            hero->setFacing(true);
            fight.add(hero); fight.add(mummy);
            auto advance = [&](int ticks){while (ticks-- > 0) fight.update(tick,&level);};
            hero->applyControls(0,false,true,false,false);
            for (int i=0; i<20 && mummy->dormant<=0; ++i) advance(1);
            require(mummy->dormant>2.99f && fight.killCount(30)==0, "pistol crumbles a mummy without kill credit");
            advance(174);
            require(mummy->dormant>0 && mummy->isActive(), "mummy stays down for the full recovery interval");
            advance(10);
            require(mummy->dormant<=0 && mummy->getHealth()==5, "ordinary gunfire permits resurrection after three seconds");
            hero->applyControls(0,false,true,false,false);
            for (int i=0; i<20 && mummy->dormant<=0; ++i) advance(1);
            require(mummy->dormant>0, "revived mummy can be knocked down again");
            advance(35);
            if (!flame) {
                window.clear(); mummy->render(0,0); capture(window,results/"mummy-crumbled.png");
                hero->placeOnTerrain(level,mummy->getX()-hero->getW()-170);
                hero->throwGrenade();
            } else {
                hero->placeOnTerrain(level,mummy->getX()-hero->getW()-38);
                hero->grantArsenal(); hero->equipKind(3);
                hero->applyControls(0,false,true,false,false);
            }
            for (int i=0; i<90 && mummy->isActive(); ++i) advance(1);
            require(!mummy->isActive() && fight.killCount(30)==1 && fight.getScore()>=150,
                    flame ? "flame permanently kills crumbled mummy" : "thrown hand grenade permanently kills crumbled mummy");
            advance(15);
            if (!flame) { window.clear(); fight.renderShots(0,0); capture(window,results/"mummy-destroyed.png"); }
            advance(200);
            require(!mummy->isActive() && fight.killCount(30)==1,"destroyed mummy stays dead and scores once");
        }
        for (bool neural : {false,true}) {
            resetGround();
            EntityManager fight;
            fight.useTerrain(&ground);
            auto* hero = new Marco;
            auto* guard = new shieldedSoldier;
            hero->placeOnTerrain(level,500); hero->immunity=20;
            guard->placeOnTerrain(level,neural ? 345 : 655);
            hero->setFacing(!neural);
            fight.add(hero); fight.add(guard);
            if (neural) {
                neat::Genome defender;
                for (int i=0;i<=neat::SensorCount+neat::ActionCount;++i) defender.nodes.push_back(i);
                defender.genes.push_back({0,neat::SensorCount,neat::SensorCount+1+neat::Turn,2.f,true});
                defender.genes.push_back({1,neat::SensorCount,neat::SensorCount+1+neat::Shoot,2.f,true});
                fight.useOpponent(defender);
            }
            auto advance = [&](int ticks){while (ticks-- > 0) fight.update(tick,&level);};
            hero->applyControls(0,false,true,false,false); advance(20);
            require(guard->getHealth()==5 && guard->isFacingRight()==neural, "shield stops a frontal pistol shot");
            int wait=0;
            while (guard->isFacingRight()==neural && wait++<240) advance(1);
            require(wait<240,"shield turns away from the actual player");
            const int shots=fight.battle.enemyShots; advance(63);
            require(guard->isFacingRight()!=neural && fight.battle.enemyShots==shots,
                    "shield holds its exposed facing for over a second without shooting");
            int openTicks=63;
            while (guard->isFacingRight()!=neural && openTicks<125) {advance(1);++openTicks;}
            require(openTicks>=92 && openTicks<=119,"reload duration stays between 1.55 and 1.95 seconds");
            require(guard->isFacingRight()==neural,"shield resumes guarding after the opening");
            int guardedTicks=0;
            while (guard->isFacingRight()==neural && guardedTicks++<190) advance(1);
            require(guardedTicks>=98 && guardedTicks<=182,
                    "successive shield openings use fresh bounded random timings");
            hero->applyControls(0,false,true,false,false); advance(20);
            require(guard->getHealth()==2,"ordinary pistol hits the exposed back");
            hero->applyControls(0,false,true,false,false); advance(20);
            require(fight.killCount(26)==1,"two rear pistol shots defeat a shield soldier during one opening");
        }
        resetGround();
        EntityManager range;
        range.useTerrain(&ground);
        auto* pilot = new Marco;
        auto* aircraft = new slugFlyer;
        auto* defender = new shieldedSoldier;
        defender->placeOnTerrain(level,710);
        aircraft->setPos(710+defender->getW()/2-aircraft->getW()/2,158);
        aircraft->tryEnter(*pilot);
        range.add(pilot); range.add(aircraft); range.add(defender);
        aircraft->aimFlyer(0,1); aircraft->applyPilotControls(0,0,true,false);
        for(int i=0;i<20;++i) range.update(tick,&level);
        require(defender->getHealth()==2,"a downward aircraft bullet penetrates the shield from above");
        aircraft->setPos(480,defender->getY());
        aircraft->aimFlyer(1,0); aircraft->launchMissile();
        for(int i=0;i<50;++i) range.update(tick,&level);
        require(range.killCount(26)==1,"frontal missile explosion defeats a guarding soldier");
    }

    static void fieldSystems(sf::RenderWindow& window, const std::filesystem::path& results)
    {
        PlayState game(SURVIVAL,true,nullptr,nullptr,NORMAL,113);
        game.transitionTime=0;
        auto key = [&](sf::Event::EventType type, sf::Keyboard::Key code){
            sf::Event e{}; e.type=type; e.key.code=code; game.handleEvent(e);
        };
        auto text = [&](const char* line){
            for (const char* p=line; *p; ++p) {
                sf::Event e{}; e.type=sf::Event::TextEntered; e.text.unicode=*p; game.handleEvent(e);
            }
        };
        for (int i=0;i<5;++i) key(sf::Event::KeyPressed,sf::Keyboard::D);
        require(!game.terminal.isOpen(),"holding D cannot open the terminal");
        for(int i=0;i<2;++i) {
            key(sf::Event::KeyReleased,sf::Keyboard::D);
            key(sf::Event::KeyPressed,sf::Keyboard::D); text("d");
        }
        key(sf::Event::KeyReleased,sf::Keyboard::D);
        require(game.terminal.isOpen(),"three distinct presses open the live terminal");
        auto& player=*game.playableCharacter;
        const int ammo=player.getAmmo(), lives=player.lives, grenades=player.grenades;
        auto command=[&](const char* line){text(line);key(sf::Event::KeyPressed,sf::Keyboard::Enter);};
        command("jama lives, 2"); command("JAMA AMMO, 5"); command("JAMA GRENADES, 10");
        require(player.lives==lives+2 && player.getAmmo()==ammo+5 && player.grenades==grenades+10,
                "all three assignment commands modify actual mission inventory");
        command("nikalo lives, 1");
        key(sf::Event::KeyPressed,sf::Keyboard::Up); key(sf::Event::KeyPressed,sf::Keyboard::Enter);
        command("RAKH SCORE, 321");command("jama lives, 4 extra");command("JAMA LIVES, 99999999999");
        require(player.lives==lives && game.entityManager->getScore()==321,"history, subtraction, assignment and invalid command isolation");
        command("dikha lives"); game.update(.54f);
        window.clear(); game.terminal.render(window); capture(window,results/"urdu-terminal.png");
        key(sf::Event::KeyPressed,sf::Keyboard::Escape);
        require(!game.terminal.isOpen(),"Escape resumes the mission");
        const int beforeTap=player.selectedGrenades();
        key(sf::Event::KeyPressed,sf::Keyboard::G); key(sf::Event::KeyPressed,sf::Keyboard::G);
        key(sf::Event::KeyReleased,sf::Keyboard::G);
        game.handleInput(window,tick);
        require(player.selectedGrenades()==beforeTap-1 && !player.outgoing.empty() &&
                player.outgoing.back().kind==AttackKind::Grenade,"quick G press and release between fixed ticks throws once");

        KeyComboDetector slow; slow.targetKey=sf::Keyboard::D;
        require(!slow.onKeyPress(slow.targetKey,0)&&!slow.onKeyPress(slow.targetKey,1100)&&
                !slow.onKeyPress(slow.targetKey,2100),"three presses outside two seconds do not activate");

        LevelManager weather; weather.init(SURVIVAL,312); weather.loadLvl(0);
        auto& level=*weather.getCurrentLvl();
        constexpr int floor=25;
        for(int col=0; col<110; ++col)
            for(int row=0;row<level.height-1;++row)
                level.setBlock(col,row,row>=floor ? BLOCK_SOLID : BLOCK_AIR);
        weather.destroyBlocks(13,floor,1);
        weather.destroyBlocks(27,floor,1);for(int col=26;col<=28;++col) level.setBlock(col,5,BLOCK_SOLID);
        weather.destroyBlocks(47,floor,1);weather.destroyBlocks(49,floor,1);
        weather.destroyBlocks(65,floor,2);
        weather.destroyBlocks(80,level.height-1,3);
        for(int i=0;i<150 && !weather.isRaining();++i) weather.update(1.f);
        require(weather.isRaining() && level.getBlock(13,floor+1)==BLOCK_AIR,"random storm begins with an empty crater");
        weather.update(4.8f);
        require(level.getBlock(13,floor)==BLOCK_AIR,"rain exposure is timed");
        weather.update(1.5f);
        require(level.getBlock(13,floor)==BLOCK_WATER && level.getBlock(13,floor+1)==BLOCK_WATER &&
                level.getBlock(12,floor+1)==BLOCK_SOLID,"rain fills an exposed three-tile crater bottom up and preserves its walls");
        require(level.getBlock(27,floor+1)==BLOCK_AIR && level.getBlock(47,floor+1)==BLOCK_AIR &&
                level.getBlock(65,floor+1)==BLOCK_AIR && level.getBlock(80,level.height-1)==BLOCK_INDESTRUCTIBLE,
                "sheltered, widened and oversized craters stay dry; bedrock survives blasts");
        Marco wetStep, dryStep;
        wetStep.placeOnTerrain(level,12*BLOCK_SIZE);dryStep.placeOnTerrain(level,36*BLOCK_SIZE);
        const int wetX=wetStep.getX(),dryX=dryStep.getX();
        for (int i=0;i<3;++i) {
            for(auto* mover:{&wetStep,&dryStep}) {mover->applyControls(1,false,false,false,false);mover->update(tick);}
        }
        require(wetStep.getX()-wetX < dryStep.getX()-dryX,"standing water in the new crater slows actual foot movement");
        window.clear();weather.render();capture(window,results/"weather.png");
        for(int i=0;i<50 && weather.isRaining();++i) weather.update(1.f);
        require(!weather.isRaining(),"the storm ends");

        Marco pilot; slugFlyer flyer; flyer.setCollisionLevel(&level);flyer.setPos(350,120);
        require(flyer.tryEnter(pilot),"pilot boards the flyer for directional combat");
        for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) if(dx||dy) {
            flyer.aimFlyer(float(dx),float(dy)); flyer.applyPilotControls(dx>0?-1:1,0,true,false);
            const auto shot=flyer.outgoing.back();const float norm=std::hypot(float(dx),float(dy));
            if(std::abs(shot.vx-600*dx/norm)>.01f || std::abs(shot.vy-600*dy/norm)>.01f ||
               std::hypot(shot.x-flyer.gunMuzzle().x,shot.y-flyer.gunMuzzle().y)>.01f)
                throw std::runtime_error("flyer direction or muzzle diverged");
            flyer.outgoing.clear();flyer.update(.15f);
        }
        flyer.aimFlyer(-1,-1);flyer.launchMissile();
        require(flyer.outgoing.back().vx<0 && flyer.outgoing.back().vy<0 && flyer.missiles[0]==3,
                "all eight moving cannon bearings and independent missile aim");
        flyer.aimFlyer(1,0);
        for (auto expected : {sf::Vector2f(0,-1), {-1,0}, {0,1}, {1,0}}) {
            for(int frame=0; frame<60; ++frame) flyer.rotateAim(90.f * tick);
            flyer.applyPilotControls(-1,0,false,false);
            const auto actual = flyer.gunDirection();
            if(std::hypot(actual.x-expected.x,actual.y-expected.y)>.002f)
                throw std::runtime_error("W/S rotation stopped or followed the hull");
        }
        flyer.rotateAim(-90);
        require(flyer.gunDirection().y>.999f,"both W/S rotation directions pass through a full circle independently of flight");
        Amphibious amphib;
        Marco secondPilot;
        amphib.setCollisionLevel(&level); amphib.setPos(360,100);
        amphib.tryEnter(secondPilot); amphib.update(tick);
        amphib.missileMode=2;
        amphib.aimFlyer(-1,-1); amphib.applyPilotControls(1,0,true,false); amphib.launchMissile();
        require(amphib.hasAirTurret() && amphib.outgoing.size()==2 &&
                amphib.outgoing[0].vx<0 && amphib.outgoing[0].vy<0 && amphib.outgoing[1].vx<0 &&
                amphib.outgoing[1].vy<0 && amphib.outgoing[1].pulse==0 && amphib.missiles[0]==2,
                "airborne amphibious slug fires its cannon and missile backward while flying forward");
        amphib.setPos(360,100);
        level.setBlock((amphib.getX()+amphib.getW()/2)/BLOCK_SIZE,(amphib.getY()+amphib.getH()/2)/BLOCK_SIZE,BLOCK_WATER);
        amphib.applyPilotControls(0,0,false,false);
        amphib.update(.55f); amphib.launchMissile();
        require(!amphib.hasAirTurret() && amphib.outgoing.back().pulse<0 && amphib.missiles[2]==2,
                "submerged amphibious slug restores its selected mariner missile");
        level.setBlock((360+amphib.getW()/2)/BLOCK_SIZE,(100+amphib.getH()/2)/BLOCK_SIZE,BLOCK_AIR);
        flyer.exitVehicle();
        pilot.placeOnTerrain(level,900); const int feet=pilot.getY()+pilot.getH(), height=pilot.getH();
        pilot.setCrouched(true);require(pilot.getH()<height && pilot.getY()+pilot.getH()==feet,"crouching lowers collision height at fixed feet");
        level.setBlock(56,(feet-height)/BLOCK_SIZE,BLOCK_SOLID);pilot.setCrouched(false);
        require(pilot.getH()<height,"standing up checks overhead clearance");
        level.setBlock(56,(feet-height)/BLOCK_SIZE,BLOCK_AIR);pilot.setCrouched(false);
        require(pilot.getH()==height,"standing height returns after clearance");

        EntityManager arena; arena.useTerrain(&weather);
        auto* soldier=new Marco; soldier->placeOnTerrain(level,600); soldier->invincible=true; arena.add(soldier);
        auto* drone=new FactoryRobot(true);drone->setPos(750,200);drone->attackWait=0; arena.add(drone);
        auto* turret=new FactoryRobot(false);turret->placeOnTerrain(level,850);turret->attackWait=0; arena.add(turret);
        const int turretX=turret->getX(), droneY=drone->getY();
        arena.update(tick,&level);
        require(arena.battle.enemyShots==3 && arena.soundEvents[size_t(SoundCue::EnemyGun)],"drone and twin-shot turret fire with hostile audio");
        for(int i=0;i<15;++i) arena.update(tick,&level);
        require(drone->getY()!=droneY && turret->getX()==turretX,"drone changes altitude while turret holds position");
        soldier->setPos(698,drone->getY()+drone->getH()*.5f-soldier->getH()*.4f);
        soldier->setFacing(true);soldier->applyControls(0,false,true,false,false);
        arena.update(tick,&level);
        require(arena.soundEvents[size_t(SoundCue::Pistol)],"a successful pistol shot produces its own cue");
        bool died=arena.soundEvents[size_t(SoundCue::EnemyDown)];
        for(int i=0;i<20;++i) {arena.update(tick,&level);died|=arena.soundEvents[size_t(SoundCue::EnemyDown)];}
        require(died && arena.killCount(33)==1,"projectile kills drone and emits a single death event");
        window.clear();arena.render(0,0);capture(window,results/"factory-encounter.png");
        for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) if(dx || dy) {
            EntityManager range;range.useTerrain(&weather);
            auto* driver=new Marco;auto* aircraft=new slugFlyer;
            aircraft->setPos(990,135);aircraft->setCollisionLevel(&level);
            range.add(driver);range.add(aircraft);aircraft->tryEnter(*driver);
            auto* dummy=new FactoryRobot(false);
            const auto center=sf::Vector2f(aircraft->getX()+aircraft->getW()*.5f,aircraft->getY()+aircraft->getH()*.5f);
            const float norm=std::hypot(float(dx),float(dy));
            dummy->setPos(int(center.x+dx*77/norm)-dummy->getW()/2,int(center.y+dy*77/norm)-dummy->getH()/2);
            range.add(dummy);aircraft->aimFlyer(float(dx),float(dy));
            aircraft->applyPilotControls(dx>0?-1:1,0,true,false);
            for(int step=0;step<9;++step)range.update(tick,&level);
            if(dummy->getHealth()!=3) throw std::runtime_error("directional flyer projectile missed target");
            if(dx==-1 && dy==-1) {
                aircraft->applyPilotControls(1,-1,true,false);
                for(int step=0;step<9;++step)range.update(tick,&level);
                aircraft->aimFlyer(float(dummy->getX()+dummy->getW()/2)-aircraft->getX()-aircraft->getW()*.5f,
                                   float(dummy->getY()+dummy->getH()/2)-aircraft->getY()-aircraft->getH()*.5f);
                aircraft->applyPilotControls(1,-1,true,false);
                for(int step=0;step<14;++step)range.update(tick,&level);
                require(range.killCount(34)==1,"airborne projectiles destroy a turret and award kill credit");
            }
        }
        require(true,"real moving-flyer shots hit enemy colliders in all eight directions");

        for(int mission : {SURVIVAL,CAMPAIGN}) {
            LevelManager region;region.init(mission,173);region.loadLvl(mission==SURVIVAL ? 1 : 0);
            EntityManager patrol;SpawnManager schedule;schedule.seedTrial(19);
            schedule.init(&patrol,region.getCurrentLvl());schedule.populate(mission==SURVIVAL ? 1 : 0);
            bool sawDrone=false,sawTurret=false;
            for(int wave=0;wave<110 && !(sawDrone && sawTurret);++wave) {
                schedule.update(8.f,640);
                for(auto* foe:patrol.actors()) if(foe->isEnemy() && foe->isActive()) {
                    sawDrone |= foe->getType()==33; sawTurret |= foe->getType()==34;
                    foe->setActive(false);
                }
                patrol.cleanup(nullptr);
            }
            require(sawDrone && sawTurret,mission==SURVIVAL ? "Survival waves deploy both new enemies" :
                    "Campaign waves deploy both new enemies");
        }
        MissionSounds mixer; mixer.init();
        std::vector<unsigned long long> fingerprints;
        for (size_t i=0;i<CueCount;++i) {
            auto& dry=mixer.buffers[i*2]; auto& wet=mixer.buffers[i*2+1];
            unsigned long long hash=1469598103934665603ull;
            if (!dry.getSampleCount() || dry.getSampleCount()!=wet.getSampleCount())
                throw std::runtime_error("empty or incomplete audio buffer");
            bool nonzero=false, filtered=false;
            for(size_t j=0;j<dry.getSampleCount();++j) {
                auto sample=dry.getSamples()[j];nonzero|=sample!=0;
                filtered|=sample!=wet.getSamples()[j]; hash=(hash^static_cast<unsigned short>(sample))*1099511628211ull;
            }
            if (!nonzero || !filtered || std::find(fingerprints.begin(),fingerprints.end(),hash)!=fingerprints.end())
                throw std::runtime_error("silent, duplicate or unfiltered effect");
            fingerprints.push_back(hash);
        }
        SoundEvents pulses;pulses.set(size_t(SoundCue::Laser));pulses.set(size_t(SoundCue::Explosion));
        mixer.update(tick,pulses,false,true,true);
        const auto voices=mixer.next;mixer.update(tick,pulses,false,true,true);
        require(voices==2 && mixer.next==voices && mixer.loops[0].getLoop() && mixer.loops[1].getLoop(),
                "distinct filtered cues, simultaneous shots and explosions, looped rain and engine, one-shot debounce");
        mixer.update(tick,{},false,false,false);
        require(mixer.loops[0].getStatus()==sf::Sound::Stopped && mixer.loops[1].getStatus()==sf::Sound::Stopped,
                "rain and engine audio stop when their events end");
    }

    static void pacing()
    {
        for(int mode:{SURVIVAL,CAMPAIGN}) {
            LevelManager terrain;terrain.init(mode,42);terrain.loadLvl(0);
            EntityManager roster; SpawnManager schedule;schedule.seedTrial(42);
            schedule.init(&roster,terrain.getCurrentLvl());schedule.populate(0);
            int lastId=0, first=0, last=0, peak=0, arrivals=0, closest=100000;
            for(int frame=1;frame<=120*60;++frame) {
                schedule.update(tick,640);
                int added=0, active=0;
                for(auto* actor:roster.actors()) {
                    if (!actor->isEnemy() || !actor->isActive()) continue;
                    ++active;
                    if(actor->entityId>lastId) {
                        ++added;
                        lastId=actor->entityId;
                        closest=std::min(closest,std::abs(actor->getX()-640));
                    }
                }
                if (added) {
                    if (added!=1 || (last && frame-last<235)) throw std::runtime_error("ordinary enemies arrived together");
                    if (!first) first=frame;
                    last=frame; ++arrivals;
                }
                peak=std::max(peak,active);
                if(frame<1800 && active>2) throw std::runtime_error("idle opening overwhelmed player");
                if(frame>1800 && frame%420==0)
                    for(auto* actor:roster.actors()) if(actor->isEnemy() && actor->isActive()) {actor->setActive(false);break;}
                roster.cleanup(nullptr);
            }
            require(first>=359 && arrivals>=10 && peak==3 && closest>=300,
                    mode==SURVIVAL ? "Survival: six-second opening, separated arrivals and bounded reinforcements" :
                    "Campaign: six-second opening, separated arrivals and bounded reinforcements");
            std::cout<<"120s mode "<<mode<<" arrivals "<<arrivals<<" peak "<<peak<<" first "<<first/60.f<<"s"<<std::endl;
        }
        LevelManager terrain;terrain.init(SURVIVAL,42);terrain.loadLvl(3);
        EntityManager actors;SpawnManager boss;boss.seedTrial(19);boss.init(&actors,terrain.getCurrentLvl());boss.populate(3);
        int previous=0, minions=0, crates=0;
        for (int frame=1;frame<65*60;++frame) {
            boss.update(tick,600);
            int alive=0;Entity* escort=nullptr;
            for(auto* e:actors.actors()) if(e->isActive()) {
                if(e->minion) {++alive;escort=e;}
                if(e->getType()==300) {++crates;e->setActive(false);}
            }
            if(alive>1) throw std::runtime_error("stacked boss escorts");
            if(escort && frame%65==0) {
                if(previous && frame-previous<260) throw std::runtime_error("boss escorts arrived too rapidly");
                previous=frame; ++minions; escort->setActive(false);
            }
            actors.cleanup(nullptr);
        }
        require(minions>=4 && crates>=1,"boss escorts arrive singly and clearing the batch still earns a supply crate");
    }
    static void run(sf::RenderWindow &window, const std::filesystem::path &results)
    {
        PlayState game(SURVIVAL, true);
        auto &em = *game.entityManager;
        auto &level = *game.levelManager->getCurrentLvl();
        auto &marco = *game.playableCharacter;
        auto *contact = new rebelSoldier();
        contact->placeOnTerrain(level, marco.getX());
        marco.placeOnTerrain(level, contact->getX());
        em.add(contact);
        game.update(tick);
        require(marco.lives == 1 && marco.isActive(),
                "enemy contact consumes exactly one life and respawns the soldier");
        for (int i = 0; i < 35; ++i)
            game.update(tick);
        require(marco.lives == 1, "respawn grace prevents repeated loss during overlap");
        marco.grenades = 3;
        game.switchSoldier();
        require(game.playableCharacter->getType() == 1 && game.playableCharacter->grenades == 10,
                "Tarma has independent base stats");
        game.switchSoldier();
        require(game.playableCharacter->grenades == 20, "Eri starts with double grenades");
        game.switchSoldier();
        game.switchSoldier();
        require(game.playableCharacter->grenades == 3 && marco.lives == 1,
                "switching preserves character inventory and lives");
        marco.invincible = true;
        game.summon(false);
        require(em.getEntity(em.getCount() - 1)->getType() == 90, "fusion companion enters mission");
        const auto restored = MissionArchive::save(game);
        for (int i = 0; i < 18; ++i)
            game.update(tick);
        MissionArchive::restore(game, restored);
        require(MissionArchive::save(game) == restored,
                "rewind restores roster, enemies, projectiles, timers, and terrain");
        for (int i = 0; i < 40; ++i)
        {
            game.timeline.capture(game);
            game.update(tick);
        }
        game.timeline.rewind();
        while (game.timeline.reversing())
            game.timeline.stepBack(game);
        require(game.timeline.branchNumber() == 2, "rewind creates an alternate timeline");
        game.timeline.switchBranch(game);
        require(game.timeline.branchNumber() == 1, "prior timeline tip can be revisited");
        // Drain the predefined schedule, then complete it at the boundary to exercise the real transition.
        for (int i = 0; i < 250; ++i)
        {
            game.spawner.update(4, marco.getX());
            for(auto* e:em.actors()) if(e->isEnemy()) e->setActive(false);
        }
        require(!game.spawner.wavesRemaining(),
                "periodic survival arrivals exhaust the predetermined level schedule");
        bool submarine = false, tara = false, para = false, grenadier = false, extraVehicle = false;
        for (int i = 0; i < em.getCount(); ++i)
        {
            auto *e = em.getEntity(i);
            submarine |= e->getType() == 72;
            tara |= e->getType() == 71;
            para |= e->landedPara;
            grenadier |= e->getType() == 31;
            extraVehicle |= e->isVehicle() && !e->isEnemy() && e->entityId > 20;
            if (e->isEnemy())
                e->setActive(false);
        }
        require(submarine && tara && para && grenadier && extraVehicle,
                "survival deploys all special enemy groups and periodic player vehicles");
        game.playableCharacter->placeOnTerrain(level,
                                               level.width * BLOCK_SIZE - game.playableCharacter->getW());
        game.training = false;
        game.sounds = std::make_unique<MissionSounds>();
        game.sounds->init();
        game.update(tick);
        require(game.stage() == 1 && game.transitionTime > 2 && game.clearedStage == 1,
                "level one clear enters the level two transition");
        for (int i = 0; i < 38; ++i)
            game.update(tick);
        window.clear();
        game.render(window);
        capture(window, results / "level-transition.png");
        for (int i = 0; i < 160; ++i)
            game.update(tick);
        window.clear();
        game.render(window);
        capture(window, results / "survival-hud.png");
        game.training = true;
        PlayState campaign(CAMPAIGN, true);
        auto *terrain = campaign.levelManager;
        auto *map = terrain->getCurrentLvl();
        for (int col : {-1000000, -460, 460, 1000000})
        {
            auto *p = campaign.getPlayerSoldier();
            p->placeOnTerrain(*map, col * BLOCK_SIZE);
            require(p->isOnGround() && p->getX() == col * BLOCK_SIZE,
                    "campaign supports signed million-block terrain coordinates");
            require(map->getBlock(col, map->height - 1) == BLOCK_INDESTRUCTIBLE,
                    "campaign bedrock remains solid");
        }
        const int col = -460, row = map->groundRow(col);
        terrain->destroyBlocks(col, row, 1);
        require(map->getBlock(col, row) == BLOCK_AIR,
                "blast removes solid voxels at negative world coordinates");
        terrain->generateCompaignPart(-460 / CHUNK_W);
        map->groundRow(1000000);
        require(map->getBlock(col, row) == BLOCK_AIR, "terrain changes survive streaming and revisiting");
        require(map->getBlock(col, map->height - 1) == BLOCK_INDESTRUCTIBLE, "blast leaves bedrock intact");
        // Enter the boss arena with a clean world, then resolve damage through the projectile system.
        PlayState bossRun(SURVIVAL, true);
        auto &arena = *bossRun.entityManager;
        auto *pilot = bossRun.getPlayerSoldier();
        pilot->invincible = true;
        for (int i = 0; i < arena.getCount(); ++i)
            if (arena.getEntity(i) != pilot)
                arena.getEntity(i)->setActive(false);
        arena.cleanup(pilot);
        bossRun.currentLevel = 3;
        bossRun.levelManager->loadLvl(3);
        auto &battlefield = *bossRun.levelManager->getCurrentLvl();
        bossRun.spawner.init(&arena, &battlefield);
        bossRun.spawner.populate(3);
        auto currentBoss = [&]() -> Entity *
        {
            for (int i = 0; i < arena.getCount(); ++i)
            {
                auto *e = arena.getEntity(i);
                if (e->isActive() && e->isBoss())
                    return e;
            }
            return nullptr;
        };
        auto strike = [&](Entity *boss, int dmg)
        {
            require(boss != nullptr, "boss form has entered its arena");
            const auto b = boss->getBounds();
            pilot->outgoing.push_back({AttackKind::Knife, float(b.x + b.width / 2), float(b.y + b.height / 2),
                                       0, 0, float(dmg), 0, .02f});
            arena.update(tick, &battlefield);
        };
        for (int phase = 0; phase < 3; ++phase)
        {
            pilot->placeOnTerrain(battlefield, phase * 800 + 180);
            for (int t = 0; t < 150 && !currentBoss(); ++t)
                bossRun.spawner.update(tick, pilot->getX());
            auto *boss = currentBoss();
            require(boss && boss->getType() == 80 + phase, "boss encounters occur in biome order");
            strike(boss, 16);
            require(boss->retreating && boss->getHealth() == 15, "boss retreats with exactly half health");
            for (int t = 0; t < 145; ++t)
                bossRun.spawner.update(tick, pilot->getX());
        }
        pilot->placeOnTerrain(battlefield, 2500);
        for (int t = 0; t < 125; ++t)
            bossRun.spawner.update(tick, pilot->getX());
        std::array<bool, 3> seen{};
        for (int form = 0; form < 3; ++form)
        {
            auto *boss = currentBoss();
            require(boss && boss->fused, "fused boss uses a live form");
            seen[boss->getType() - 80] = true;
            strike(boss, 50);
            bossRun.spawner.update(tick, pilot->getX());
        }
        require(seen[0] && seen[1] && seen[2] && bossRun.spawner.bossCleared(),
                "all three independent fused health pools must be defeated");
        ScoreEntry entry;
        entry.init("TEST", 765, "CAMPAIGN", 3, true);
        auto scoreFile = results / "scores.csv";
        {
            std::ofstream out(scoreFile);
            entry.writeTo(out);
        }
        char line[256]{};
        {
            std::ifstream in(scoreFile);
            in.getline(line, 256);
        }
        ScoreEntry read;
        require(read.readFrom(line) && read.totalScore == 765 && read.level == 3 && read.flawless &&
                    std::string(read.gameMode) == "CAMPAIGN",
                "completed runs keep mode, score, level and flawless flag on disk");
        PlayerStyle style, loaded;
        require(style.load("profile-schema.csv"), "fingerprint schema loads");
        StyleInput human;
        human.movement = -1;
        human.shoot = true;
        for (int i = 0; i < 650; ++i)
            style.observe(human);
        require(style.save(results / "profile.csv") && loaded.load(results / "profile.csv"),
                "learned style exports and imports");
        auto autopilot = loaded.imitate(300, false);
        require(autopilot.movement == -1 && autopilot.shoot,
                "imported fingerprint reproduces retreat-and-shoot behavior");
        sf::SoundBuffer ref;
        require(ref.loadFromFile("Sprites/ValarMorghulis.wav"), "voice reference loads");
        std::vector<sf::Int16> samples(ref.getSamples(), ref.getSamples() + ref.getSampleCount());
        auto sig = missionAudio::fingerprint(samples, ref.getSampleRate());
        require(missionAudio::similarity(sig, sig) > .9f && missionAudio::similarity(sig, {}) == 0,
                "voice matcher accepts reference and rejects silence");
        missionAudio::VoiceInput mic;
        std::array<sf::Int16,2048> block{};
        require(!mic.accept(block.data(),block.size(),sig) && mic.inputLevel()==0,
                "quiet microphone block leaves the meter at zero");
        bool detected=false;
        float peak=0;
        const size_t monoSamples=ref.getSampleCount()/ref.getChannelCount();
        const size_t length=monoSamples*16000/ref.getSampleRate();
        for(size_t pos=0;pos<length;pos+=block.size()) {
            size_t n=std::min(block.size(),length-pos);
            for(size_t j=0;j<n;++j)
                block[j]=samples[((pos+j)*ref.getSampleRate()/16000)*ref.getChannelCount()];
            detected |= mic.accept(block.data(),n,sig);
            peak=std::max(peak,mic.inputLevel());
        }
        block.fill(0);
        for(int i=0;i<3;++i) detected |= mic.accept(block.data(),block.size(),sig);
        require(detected && peak>0 && mic.inputLevel()==0,
                "Windows capture block path meters the bundled phrase and recognizes it after a pause");
        double before = 0, after = 0;
        for (size_t i = 0; i < samples.size(); ++i)
        {
            samples[i] = sf::Int16(16000 * std::sin(2 * 3.14159265 * 6000 * i / 44100));
            before += double(samples[i]) * samples[i];
        }
        missionAudio::lowPass(samples.data(), samples.size(), 1, 44100);
        for (auto v : samples)
            after += double(v) * v;
        require(after < before * .05, "underwater FFT filter removes high-frequency energy");
    }
};
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try
    {
        sf::RenderWindow window(sf::VideoMode(SCREEN_W, SCREEN_H), "Mission scenario checks", sf::Style::None);
        window.setVisible(false);
        require(Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF"), "assets and font load");
        MissionScenarios::pickupsAndFire(window,argv[1]);
        MissionScenarios::combatOpenings(window, argv[1]);
        MissionScenarios::pacing();
        MissionScenarios::fieldSystems(window, argv[1]);
        MissionScenarios::run(window, argv[1]);
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
