// Link this scenario executable with the game's Debug x64 objects, excluding Source.obj.
#include "Game.h"
#include "Enemy.h"
#include "Renderer.h"
#include "Wingman.h"
#include "MissionDisplay.h"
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
                "21 distinct filtered cues, simultaneous shots and explosions, looped rain and engine, one-shot debounce");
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
