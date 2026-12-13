#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "SelfPlay.h"
#include "CombatPolicy.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
constexpr int TrialLimit = 30 * 60 * 60; // Staggered survival rosters span three stages before the boss.
constexpr int StallLimit = 60 * 60; // Allow a full patrol sweep and the next staggered arrival.
constexpr int DecisionInterval = 6;
constexpr unsigned Courses[]={42,173};
std::optional<neat::Champion> startingChampion(const std::filesystem::path& path)
{
    auto best=neat::loadChampion(path);
    std::error_code accessError;
    const bool hasSession=std::filesystem::exists(path.wstring()+L".session",accessError);
    if (!best && !hasSession && !accessError && path==neat::championPath()) {
        best=neat::loadChampion(path.parent_path()/"neat-best-v3.txt");
        if(!best)best=neat::loadChampion(path.parent_path()/"neat-best-v2.txt");
        if(!best)best=neat::loadChampion(path.parent_path()/"neat-best-v1.txt");
    }
    return best;
}

float normalized(float value, float scale)
{
    return std::clamp(value / scale, -1.f, 1.f);
}
}

Entity& PlayState::controlledActor() const
{
    if (!playableCharacter->isActive()) {
        for (int i = 0; i < entityManager->getCount(); ++i) {
            auto* vehicle = dynamic_cast<Vehicle*>(entityManager->getEntity(i));
            if (vehicle && vehicle->getOccupier() == playableCharacter) return *vehicle;
        }
    }
    return *playableCharacter;
}

EntityRect PlayState::actorOnScreen() const
{
    auto body = controlledActor().getBounds();
    body.x -= levelManager->getCamX();
    body.y -= levelManager->getCamY();
    return body;
}

neat::Inputs PlayState::observe() const
{
    neat::Inputs inputs{};
    Entity& actor = controlledActor();
    const auto body = actor.getBounds();
    const int x = body.x + body.width / 2, y = body.y + body.height / 2;
    const Level& level = *levelManager->getCurrentLvl();
    inputs[neat::Health] = normalized(playableCharacter->getHealth(), float(playableCharacter->getMaxHealth()));
    inputs[neat::Grounded] = actor.isOnGround();
    inputs[neat::VerticalSpeed] = normalized(actor.getSpeedY(), MAX_FALL);
    inputs[neat::Facing] = actor.isFacingRight() ? 1.f : -1.f;
    inputs[neat::Position] = normalized(float(x), float(level.width * BLOCK_SIZE));
    auto terrain = [&](int offset) {
        int col = int(std::floor(double(x+offset)/BLOCK_SIZE));
        if(!level.generator)col=std::clamp(col,0,level.width-1);
        for (int row = 0; row < level.height; ++row) {
            const char tile = level.getBlock(col, row);
            if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE)
                return normalized(float(row * BLOCK_SIZE - body.y - body.height), 96.f);
        }
        return 1.f;
    };
    inputs[neat::TerrainLeft] = terrain(-body.width / 2 - BLOCK_SIZE);
    inputs[neat::TerrainRight] = terrain(body.width / 2 + BLOCK_SIZE);
    auto* mount = dynamic_cast<Vehicle*>(&actor);
    const bool airTurret = mount && mount->hasAirTurret();
    inputs[neat::Mounted] = mount ? (airTurret ? 1.f : 0.5f) : 0.f;

    inputs[neat::Ammo]=playableCharacter->getAmmo()<0 ? 1.f:normalized(float(playableCharacter->getAmmo()),100);
    inputs[neat::Grenades]=normalized(float(playableCharacter->grenades),20);
    inputs[neat::Lives]=normalized(float(livesRemaining()),8);
    inputs[neat::Injury]=normalized(float(playableCharacter->getDamageState()),2);
    inputs[neat::Underwater]=level.getBlock(int(std::floor(float(x)/BLOCK_SIZE)),y/BLOCK_SIZE)==BLOCK_WATER;
    const bool hasGrenade = playableCharacter->grenades>0 || playableCharacter->fireBombs>0;
    const bool hasExplosives = mount && mount->getType()!=60 ?
        mount->missiles[mount->missileSlot()]>0 :
        hasGrenade || (!mount && (playableCharacter->weaponKind()==2 || playableCharacter->weaponKind()==3));
    Entity* target = nullptr;
    Entity* refill = nullptr;
    bool needsExplosive = false, weakVehicle = mount && mount->getHealth() < mount->getMaxHealth()/3;
    float refillDistance = float(SCREEN_W);
    float nearestEnemy = std::numeric_limits<float>::max(), nearestShot = nearestEnemy;
    for (int i = 0; i < entityManager->getCount(); ++i) {
        Entity* e = entityManager->getEntity(i);
        if (!e->isActive() || e->reserved || (e->dormant>0 && e->getType()!=30)) continue;
        if (e==&actor || e->getX()+e->getW()<levelManager->getCamX() ||
            e->getX()>levelManager->getCamX()+SCREEN_W || e->getY()+e->getH()<levelManager->getCamY() ||
            e->getY()>levelManager->getCamY()+SCREEN_H) continue;
        auto* parked = dynamic_cast<Vehicle*>(e);
        const bool vehicle = parked && !parked->isEnemy() && !parked->getOccupier() &&
            (parked->getType()==60 ? hasGrenade : parked->missiles[0]>0);
        const bool supply = e->getType()==300 || (e->getType()==299 && !e->getIsFree());
        const float itemDistance = std::hypot(float(e->getX()+e->getW()/2-x),float(e->getY()+e->getH()/2-y));
        if ((supply || vehicle) && itemDistance < refillDistance) { refill=e; refillDistance=itemDistance; }
        if (!mount && vehicle && body.overlaps(e->getBounds())) inputs[neat::VehicleNearby] = 1.f;
        if(supply && body.overlaps(e->getBounds()))inputs[neat::SupplyNearby]=1;
        if (!e->isEnemy() || e->retreating) continue;
        if (e->getType()==30 && !hasExplosives) { needsExplosive=true; continue; }
        auto sense = [&](int targetX, int targetY, float& nearest, neat::Sensor present,
                         neat::Sensor dx, neat::Sensor dy) {
            const float deltaX = float(targetX - x), deltaY = float(targetY - y);
            const float squared = deltaX * deltaX + deltaY * deltaY;
            if (squared >= nearest) return;
            nearest = squared;
            inputs[present] = 1.f;
            inputs[dx] = normalized(deltaX, float(SCREEN_W));
            inputs[dy] = normalized(deltaY, float(SCREEN_H / 2));
        };
        const float oldDistance = nearestEnemy;
        sense(e->getX() + e->getW() / 2, e->getY() + e->getH() / 2,
            nearestEnemy, neat::EnemyPresent, neat::EnemyX, neat::EnemyY);
        if(nearestEnemy < oldDistance) target=e;
        if (e->getShowBullet())
            sense(e->getBulletX(), e->getBulletY(), nearestShot, neat::ShotPresent, neat::ShotX, neat::ShotY);
    }
    // The exit matters only once the finite stage is clear. On the boss stage
    // moving to the next arena is also necessary between encounters.
    bool patrol = training && !level.generator && !level.isBossLvl &&
        (spawner.wavesRemaining() || std::any_of(entityManager->actors().begin(),entityManager->actors().end(),
            [](const Entity* e){return e->isEnemy() && e->activeNow();}));
    inputs[neat::ObjectiveX] = level.generator ? 0.f : patrol ? float(searchDirection) : 1.f;
    if ((patrol || level.generator) && !target) {
        const int direction=spawner.patrolDirection(x,levelManager->getCamX());
        if (direction) inputs[neat::ObjectiveX]=float(direction);
    }
    if (target) {
        auto enemy = target->getBounds();
        const float dx = enemy.x + enemy.width*.5f - x;
        const float sign = dx>=0 ? 1.f : -1.f;
        const float distance = std::abs(dx);
        const float muzzleX = airTurret ? float(x) : x + sign*body.width*.5f;
        const float muzzleY = airTurret ? float(y) : body.y + body.height*.4f;
        const float forward = std::max(1.f, sign*(enemy.x+enemy.width*.5f-muzzleX));
        const float vertical = muzzleY - (enemy.y+enemy.height*.5f);
        const float angle = std::atan2(vertical,forward)*float(180./PI);
        // The output decoder maps tanh(net) back to the permitted angle.
        inputs[neat::TargetBearing] = std::atanh(std::clamp(angle/100.f,-.95f,.95f));
        inputs[neat::TargetSide] = sign;
        inputs[neat::OpponentVX]=std::clamp(target->getSpeedX()/400.f,-1.f,1.f);
        inputs[neat::OpponentVY]=std::clamp(target->getSpeedY()/600.f,-1.f,1.f);
        inputs[neat::AirborneTarget]=std::clamp(-vertical/160.f,-1.f,1.f);
        const bool armored=target->getType()==30 || (target->getType()==26 && target->isFacingRight()==(dx<0));
        const float range = armored ? (actor.isVehicle() ? 245.f : 165.f) : 210.f;
        inputs[neat::ObjectiveX] = sign*std::clamp((distance - range)/120.f, -1.f, 1.f);
        bool belowFootArc=!actor.isVehicle() && vertical < -enemy.height*.42f;
        if(belowFootArc)inputs[neat::ObjectiveX]=sign;
        float ordnanceRange = distance;
        bool inRange = distance < 420.f;
        if (!mount || mount->getType()==60) {
            // Landing range of the grenade thrown at 45 degrees from this muzzle.
            constexpr float component=350.f*.70710678f;
            const float discriminant=component*component-2*GRAVITY*vertical;
            const float landing=component*(component+std::sqrt(std::max(0.f,discriminant)))/GRAVITY;
            ordnanceRange=std::clamp(landing,55.f,260.f)+body.width*.5f;
            inRange = discriminant > 0 && std::abs(distance-ordnanceRange)<48+enemy.width*.5f;
            if (armored) inputs[neat::ObjectiveX]=sign*std::clamp((distance-ordnanceRange)/62.f,-1.f,1.f);
        }
        inputs[neat::BlastTarget] = (armored || belowFootArc) && inRange;
        inputs[neat::CloseTarget] = distance < 65;
        // Advance to regain line of sight if the ground intersects the shot.
        for(int step=1;step<16 && distance<700;++step) {
            float fraction=step/16.f;
            int col=int(std::floor((muzzleX+sign*forward*fraction)/BLOCK_SIZE));
            int row=int(std::floor((muzzleY-vertical*fraction)/BLOCK_SIZE));
            char tile=level.getBlock(col,row);
            if(tile==BLOCK_SOLID || tile==BLOCK_INDESTRUCTIBLE) {
                inputs[neat::Obstructed]=1;
                inputs[neat::ObjectiveX]=sign;
                break;
            }
        }
    }
    if ((!target && needsExplosive) || weakVehicle) {
        if (refill) {
            const auto item=refill->getBounds();
            const bool alongside=body.x < item.x+item.width && item.x < body.x+body.width;
            inputs[neat::ObjectiveX]=alongside ? 0.f : item.x+item.width*.5f>x ? 1.f : -1.f;
            if (mount) {
                const float delta=item.y+item.height*.5f-y;
                inputs[neat::AirborneTarget]=body.overlaps(item) ? 0.f : delta>0 ? 1.f : -1.f;
                if (refill->isVehicle() && body.overlaps(item)) inputs[neat::VehicleNearby]=4.f;
            }
        } else if (mount && !hasExplosives && hasGrenade) inputs[neat::VehicleNearby]=4.f;
        else if (!target) inputs[neat::ObjectiveX]=float(searchDirection);
    }
    // A blast may leave a ledge taller than the walking step, including between encounters.
    const float travel = inputs[neat::ObjectiveX];
    const float clearance = airTurret ? .20f : -.18f;
    if ((travel > .05f && inputs[neat::TerrainRight]<clearance) ||
        (travel < -.05f && inputs[neat::TerrainLeft]<clearance))
        inputs[neat::Obstructed]=1.f;
    for(const auto& shot : entityManager->projectiles()) {
        if(!shot.hostile || shot.x<levelManager->getCamX() || shot.x>levelManager->getCamX()+SCREEN_W ||
           shot.y<levelManager->getCamY() || shot.y>levelManager->getCamY()+SCREEN_H) continue;
        float dx=shot.x-x, dy=shot.y-y, distance=dx*dx+dy*dy;
        if(distance>=nearestShot) continue;
        nearestShot=distance; inputs[neat::ShotPresent]=1;
        inputs[neat::ShotX]=normalized(dx,SCREEN_W); inputs[neat::ShotY]=normalized(dy,SCREEN_H/2);
    }
    return inputs;
}

void PlayState::drive(const neat::Outputs& actions, bool interact)
{
    const int movement = int(actions[neat::Move] > 0.2f) - int(actions[neat::Move] < -0.2f);
    const bool up = actions[neat::Jump] > 0.25f, shoot = actions[neat::Shoot] > 0.25f;
    auto pressed=[&](neat::Action key){return actions[key]>.35f && lastActions[key]<=.35f;};
    const bool mounted=controlledActor().isVehicle();
    if(std::abs(actions[neat::Turn])>.15f) controlledActor().setFacing(actions[neat::Turn]>0);
    playableCharacter->aim=std::clamp(actions[neat::Aim]*100.f,mounted ? -90.f : 0.f,90.f);
    if (!playableCharacter->grenades && playableCharacter->fireBombs && playableCharacter->getType()!=2)
        playableCharacter->fireBombSelected=true;
    playableCharacter->extraControls(!mounted && actions[neat::Throw]>.22f,pressed(neat::Special),!mounted && pressed(neat::Cycle),actions[neat::Collect]>.1f,false);
    if (auto* vehicle = dynamic_cast<Vehicle*>(&controlledActor())) {
        if (vehicle->hasAirTurret()) {
            const float angle=playableCharacter->aim*float(PI/180.);
            vehicle->aimFlyer((controlledActor().isFacingRight()?1.f:-1.f)*std::cos(angle), -std::sin(angle));
        }
        if(pressed(neat::Cycle))vehicle->missileMode=(vehicle->missileMode+1)%3;
        if(actions[neat::Throw]>.22f)vehicle->launchMissile();
        if(vehicle->getType()!=61 && movement!=0 && std::abs(actions[neat::Turn])>.25f &&
           (movement>0)!=(actions[neat::Turn]>0))playableCharacter->aim=180.f-playableCharacter->aim;
        const int vertical = int(actions[neat::Descend] > 0.15f) - int(up || actions[neat::Descend]<-.15f);
        vehicle->applyPilotControls(movement, vertical, shoot, interact);
    } else {
        playableCharacter->applyControls(movement, up, shoot, actions[neat::Melee] > 0.25f && !playableCharacter->getMeleeAttack(), interact);
    }
    lastActions=actions;
}

struct SelfPlayState::Trial {
    PlayState world;
    neat::Outputs actions{};
    neat::Network network;
    int ticks = 0, idle = 0, lastKills = 0, lastStage = 0, lastScore = 0;
    bool useDown = false, finished = false;
    double fitness=0, enemyFitness=0;

    explicit Trial(const neat::Genome& genome,const neat::Genome& enemy,int course=0) : world(course==0?SURVIVAL:CAMPAIGN,true,nullptr,nullptr,NORMAL,Courses[course]),network(genome) {world.useOpponent(enemy);}

    void step(float dt)
    {
        if (finished) return;
        if (ticks % DecisionInterval == 0) {
            actions = network.activate(world.observe());
        }
        const bool use=actions[neat::UseVehicle]>.25f;
        world.drive(actions,use && !useDown);useDown=use;
        world.update(dt);
        ++ticks;
        Entity& actor = world.controlledActor();
        const int kills = world.enemyKills(), stage = world.stage();
        const bool progress = kills > lastKills || stage != lastStage || world.score > lastScore;
        idle = progress ? 0 : idle+1;
        lastKills=kills;lastStage=stage;lastScore=world.score;
        // Stage completion dominates quota credit, and quota credit dominates survival.
        // Raw distance and elapsed time carry no reward.
        const auto& battle=world.battle();
        int cleared=stage;
        if(stage>=MAX_LEVELS-1 && world.levelMode()==CAMPAIGN)cleared=stage-(MAX_LEVELS-2);
        fitness=std::max(0.,cleared*1000000. + world.campaignProgress()*1000.
            + std::min(kills,400)*100. + std::min(world.score,50000)*.01 - (8-world.livesRemaining())*5. + std::min(500.f,battle.damageDealt)*.2);
        double accuracy=battle.enemyShots?std::min(1.,battle.damageTaken/(3.*battle.enemyShots)):0.;
        enemyFitness=std::max(0.,battle.damageTaken*2. + (8-world.livesRemaining())*150.
            + 30.*accuracy + (world.livesRemaining()==0 ? 1200. : 0.) - kills*2.);
        finished=world.simulationEnded() || !actor.isActive() || ticks>=TrialLimit || idle>=StallLimit;

    }
};

SelfPlayState::SelfPlayState(GameStateManager& owner, Leaderboard& leaderboard,
    std::filesystem::path record, unsigned seed)
    : manager(owner), board(leaderboard), recordPath(std::move(record)), best(startingChampion(recordPath)),
      playerSeed(combat::founder(false)),enemySeed(combat::founder(true)),
      population(seed,&playerSeed),opponents(seed^0x31e455u,&enemySeed)
{
    enemyPath=recordPath==neat::championPath()?recordPath.parent_path()/"enemy-best-v4.txt":std::filesystem::path(recordPath.string()+".enemy");
    sessionPath=recordPath.string()+".session";
    enemyBest=neat::loadChampion(enemyPath);
    loadSession();
    candidate=std::make_unique<Trial>(population.candidate(),opponents.candidate(),course);
    if (soundtrack.openFromFile("Sprites/themeSong1.ogg")) {
        soundtrack.setLoop(true);
        soundtrack.play();
    }
    caption.setFont(Renderer::font);
    caption.setCharacterSize(14);
}

SelfPlayState::~SelfPlayState()
{
    saveSession();
    if(savePending && best)neat::saveChampion(recordPath,*best);
}

void SelfPlayState::recordCandidate()
{
    const double aggregate=(firstCourseFitness+candidate->fitness)/2.;
    if (!best || aggregate > best->fitness) {
        best = neat::Champion{aggregate, population.candidate()};
        savePending = true;
    }
    const double hostile=(firstEnemyFitness+candidate->enemyFitness)*.5;
    if(!enemyBest || hostile>enemyBest->fitness){
        enemyBest=neat::Champion{hostile,opponents.candidate()};
        neat::saveChampion(enemyPath,*enemyBest);
    }
    if (savePending) savePending = !neat::saveChampion(recordPath, *best);
}

void SelfPlayState::startComparison()
{
    comparison.reset();
    if (comparing && best) {
        referenceFitness = best->fitness;
        comparison = std::make_unique<Trial>(best->genome,opponents.candidate(),course);
    }
}

void SelfPlayState::toggleComparison()
{
    comparing = !comparing;
    startComparison();
}

void SelfPlayState::handleInput(sf::RenderWindow&, float)
{
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
        manager.setState(new Menu(&manager, board));
        return;
    }
    const bool b = sf::Keyboard::isKeyPressed(sf::Keyboard::B);
    const bool tab = sf::Keyboard::isKeyPressed(sf::Keyboard::Tab);
    if (b && !bDown) toggleComparison();
    if (tab && !tabDown) fast = !fast;
    const bool tabStats=sf::Keyboard::isKeyPressed(sf::Keyboard::F2);
    if(tabStats && !statsDown)stats=!stats;
    statsDown=tabStats;
    const bool reset=sf::Keyboard::isKeyPressed(sf::Keyboard::LControl)&&sf::Keyboard::isKeyPressed(sf::Keyboard::LShift)&&sf::Keyboard::isKeyPressed(sf::Keyboard::F12);
    if(reset && !resetDown)resetSession();
    resetDown=reset;
    bDown = b;
    tabDown = tab;
}

void SelfPlayState::update(float dt)
{
    for (int step = 0; step < (fast ? 8 : 1); ++step) {
        if(candidate->finished) {
            clears+=candidate->world.stage()>0;
            victories+=candidate->world.stage()>=MAX_LEVELS;
            losses+=candidate->world.livesRemaining()==0;
            if(course==0) {
                firstCourseFitness=candidate->fitness;firstEnemyFitness=candidate->enemyFitness;course=1;
            } else {
                population.finish((firstCourseFitness+candidate->fitness)/2.);
                opponents.finish((firstEnemyFitness+candidate->enemyFitness)/2.);
                if(population.candidateNumber()==1){
                    history.push_back({population.lastAverage,opponents.lastAverage,clears,losses,victories});
                    clears=losses=victories=0;
                }
                course=0;
            }
            saveSession();
            candidate=std::make_unique<Trial>(population.candidate(),opponents.candidate(),course);
            startComparison();
        }
        candidate->step(dt);
        if(comparison) {
            // Bound replay work so enabling a benchmark late in a long mission stays responsive.
            for(int replay=0;replay<4 && !comparison->finished && comparison->ticks<candidate->ticks;++replay)
                comparison->step(dt);
        }
        if(candidate->finished && course==1)recordCandidate();
    }
}

void SelfPlayState::label(sf::RenderWindow& window, const std::string& text, float y, const sf::Color& color)
{
    caption.setString(text);
    float scale=std::min(1.f,(SCREEN_W-28.f)/std::max(1.f,caption.getLocalBounds().width));
    caption.setScale(scale,scale);
    caption.setFillColor(color);
    caption.setPosition(14.f, y);
    window.draw(caption);
}

void SelfPlayState::drawLane(sf::RenderWindow& window, Trial& trial, float top, float height)
{
    const auto original = window.getView();
    const auto viewport = original.getViewport();
    const auto body = trial.world.actorOnScreen();
    const float center = std::clamp(body.y + body.height / 2.f, height / 2, SCREEN_H - height / 2);
    sf::View lane({SCREEN_W / 2.f, center}, {float(SCREEN_W), height});
    lane.setViewport({viewport.left, viewport.top + viewport.height * top / SCREEN_H,
        viewport.width, viewport.height * height / SCREEN_H});
    window.setView(lane);
    trial.world.render(window);
    sf::CircleShape marker(7.f, 3);
    marker.setOrigin(7.f, 7.f);
    marker.setRotation(180.f);
    marker.setPosition(body.x + body.width / 2.f, std::max(center - height / 2.f + 9.f, body.y - 11.f));
    marker.setFillColor(&trial == comparison.get() ? sf::Color(255, 200, 73) : sf::Color(123, 230, 255));
    marker.setOutlineColor(sf::Color(20, 22, 28));
    marker.setOutlineThickness(1.f);
    window.draw(marker);
    window.setView(original);
}

void SelfPlayState::render(sf::RenderWindow& window)
{
    const sf::Color gold(255, 200, 73);
    const float split = comparison ? SCREEN_H / 2.f : float(SCREEN_H);
    drawLane(window, *candidate, 66.f, split - 66.f);
    std::ostringstream status;
    status << "GEN " << population.generation() << "   PLAYER " << population.candidateNumber()
        << "/" << neat::Population::Size << "   COURSE " << course+1 << "/2   SPECIES " << population.speciesCount()
        << "   FITNESS " << int(candidate->fitness) << "   BEST ";
    if (best) status << int(best->fitness); else status << "--";
    label(window, status.str(), 8.f, sf::Color::White);
    std::string controls = comparing && !best ? "B: WAITING FOR FIRST RUN" : "B: COMPARE BEST";
    if (comparison) controls = "B: HIDE BEST";
    controls += fast ? "   TAB: SPEED 8X" : "   TAB: SPEED 1X";
    controls += "   KILLS " + std::to_string(candidate->world.enemyKills()) +
        "   LVL " + std::to_string(std::min(MAX_LEVELS,candidate->world.stage()+1)) + "   " + candidate->world.objective();
    controls += "   F2 STATS";
    if (savePending) controls += "   SAVE PENDING";
    label(window, controls, 36.f, gold);
    if (comparison) {
        drawLane(window, *comparison, split + 38.f, SCREEN_H - split - 38.f);
        label(window, std::string(!comparison->finished && comparison->ticks<candidate->ticks ? "SYNCING   " : "") + "ALL-TIME BEST   RECORD " + std::to_string(int(referenceFitness))
            + "   LIVE FITNESS " + std::to_string(int(comparison->fitness)), split + 10.f, gold);
    }
    if(stats) {
        sf::RectangleShape panel({float(SCREEN_W),190.f});panel.setPosition(0,74);panel.setFillColor({12,21,30,238});window.draw(panel);
        label(window,"SIDE       LIVE       RECORD       LAST GEN AVG       SPECIES       NODES",84,gold);
        auto row=[&](const char* name,double live,const auto& champion,const auto& pop,float y){
            std::ostringstream line;line<<std::left<<std::setw(11)<<name<<std::setw(11)<<int(live)<<std::setw(13)
                <<(champion?int(champion->fitness):0)<<std::setw(19)<<int(pop.lastAverage)<<std::setw(14)<<pop.speciesCount()<<pop.candidate().nodes.size();
            label(window,line.str(),y,sf::Color::White);
        };
        row("PLAYER",candidate->fitness,best,population,110);
        row("ENEMIES",candidate->enemyFitness,enemyBest,opponents,134);
        label(window, "WINS "+std::to_string(victories)+"   CLEARS "+std::to_string(clears)+"   SQUAD DEFEATS "+std::to_string(losses)+"     CTRL+SHIFT+F12 RESET",160,gold);
        if(history.size()>1){
            const int first=std::max(0,int(history.size())-64);
            for(bool hostile:{false,true}){
                sf::VertexArray graph(sf::LineStrip);double peak=1;
                for(int i=first;i<int(history.size());++i)peak=std::max(peak,hostile?history[i].enemy:history[i].player);
                for(int i=first;i<int(history.size());++i)graph.append({{15.f+(i-first)*16.f,float(248-55*(hostile?history[i].enemy:history[i].player)/peak)},hostile?gold:sf::Color::Cyan});
                window.draw(graph);
            }
        }
    }
}
void SelfPlayState::saveSession() {
    std::error_code error;
    if(!sessionPath.parent_path().empty())std::filesystem::create_directories(sessionPath.parent_path(),error);
    auto tmp=sessionPath;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    std::ofstream file(tmp);
    if(!file)return;
    file<<std::setprecision(17)<<"DUEL2 "<<course<<' '<<firstCourseFitness<<' '<<firstEnemyFitness<<' '<<clears<<' '<<losses<<' '<<victories<<' '<<history.size()<<'\n';
    for(const auto& e:history)file<<e.player<<' '<<e.enemy<<' '<<e.clears<<' '<<e.losses<<' '<<e.victories<<'\n';
    population.write(file);opponents.write(file);
    file.close();
    if(file)MoveFileExW(tmp.c_str(),sessionPath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
void SelfPlayState::loadSession() {
    std::ifstream file(sessionPath);
    std::string tag;int round,c,l,v=0;double pf,ef;std::size_t n;
    if(!(file>>tag>>round>>pf>>ef>>c>>l) || (tag!="DUEL1" && tag!="DUEL2") || round<0 || round>1)return;
    if(tag=="DUEL2" && !(file>>v))return;
    if(!(file>>n) || n>1000000)return;
    std::vector<Epoch> log(n);
    for(auto& e:log) {
        if(!(file>>e.player>>e.enemy>>e.clears>>e.losses))return;
        if(tag=="DUEL2" && !(file>>e.victories))return;
    }
    auto p=population,h=opponents;
    if(!p.read(file)||!h.read(file)||p.generation()!=h.generation()||p.candidateNumber()!=h.candidateNumber())return;
    population=std::move(p);opponents=std::move(h);history=std::move(log);course=round;
    clears=c;losses=l;victories=v;firstCourseFitness=pf;firstEnemyFitness=ef;
}
void SelfPlayState::resetSession() {
    const auto suffix=L".before-reset-"+std::to_wstring(GetTickCount64());
    std::vector<std::filesystem::path> archived;
    for(const auto& path:{recordPath,enemyPath,sessionPath}) {
        std::error_code ec;
        if(std::filesystem::exists(path,ec)) {
            std::filesystem::rename(path,path.wstring()+suffix,ec);
            if(!ec)archived.push_back(path);
        }
        if(ec){
            for(auto it=archived.rbegin();it!=archived.rend();++it)
                std::filesystem::rename(it->wstring()+suffix,*it,ec);
            return;
        }
    }
    population=neat::Population(42,&playerSeed);opponents=neat::Population(173,&enemySeed);
    best.reset();enemyBest.reset();history.clear();clears=losses=victories=course=0;firstCourseFitness=firstEnemyFitness=0;
    savePending=false;candidate=std::make_unique<Trial>(population.candidate(),opponents.candidate());startComparison();saveSession();
}
