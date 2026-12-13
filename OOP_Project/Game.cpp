#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Game.h"
#include "Wingman.h"
#include "MissionDisplay.h"
#include "GameTextures.h"
#include "CombatPolicy.h"
#include <bit>
#include "Renderer.h"
#include "SelfPlay.h"
#include "Soldier.h"
#include "Weapon.h"
#include "Enemy.h"
#include"Vehicle.h"
#include "Collectible.h"
#include "InteractableObject.h"
#include "SpawnManager.h"

namespace {
constexpr const char* gunNames[] = {"PISTOL","HMG","ROCKET","FLAME","LASER"};
}

void Menu::moveButton() {
	float newY = MENU_START_Y + selection * OBJECT_SPACING;
	selectionButton.setPosition(MENU_X, newY);
}

const float Menu::COOLDOWN = 0.18;
const float Menu::MENU_X = 310.0;
const float Menu::MENU_START_Y = 310.0;
const float Menu::OBJECT_SPACING = 72.0;
const float Menu::BUTTONW = 380.0;
const float Menu::BUTTONH = 58.0;

void Menu::updateColors() {
	for (int i = 0; i < MENU_COUNT; i++) {

		if (i == selection) menuObjects[i].setFillColor(sf::Color(15, 15, 15));
		else
			menuObjects[i].setFillColor(sf::Color(170, 170, 170));
	}
}

Menu::Menu(GameStateManager* mgr,Leaderboard&board): selection(0), showEnter(true), manager(mgr),board(board) {
	menuObjects = new sf::Text[MENU_COUNT];
	voice.listen("Sprites/ValarMorghulis.wav");

	font.loadFromFile("Sprites/ARCADE_N.TTF");
	titleText.setFont(font);
	titleText.setString("METAL SLUG");
	titleText.setCharacterSize(68);
	titleText.setFillColor(sf::Color(255, 188, 0));
	titleText.setPosition(148.0, 90.0);

	music.openFromFile("Sprites/Mainmenu.ogg");
	music.setLoop(true);
	music.play();

	strickeForceText.setFont(font);
	strickeForceText.setString("PEREGRINE FALCON STRIKE FORCE");
	strickeForceText.setCharacterSize(11);
	strickeForceText.setFillColor(sf::Color(180, 55, 55));
	strickeForceText.setPosition(152.0, 190.0);

	titleUnderline.setSize(sf::Vector2f(BUTTONW, 2.0));
	titleUnderline.setFillColor(sf::Color(255, 188, 0, 140));
	titleUnderline.setPosition(MENU_X, MENU_START_Y - 28.0);

	selectionButton.setSize(sf::Vector2f(BUTTONW, BUTTONH));
	selectionButton.setFillColor(sf::Color(255, 188, 0));
	selectionButton.setPosition(MENU_X, MENU_START_Y);

	const char* labels[MENU_COUNT] = {
		"SURVIVAL MODE",
		"CAMPAIGN MODE",
		"SELF PLAY",
		"LEADERBOARD",
		"EXIT"
	};


	for (int i = 0; i < MENU_COUNT; i++) {
		menuObjects[i].setFont(font);
		menuObjects[i].setString(labels[i]);
		menuObjects[i].setCharacterSize(24);

		menuObjects[i].setPosition(MENU_X + 20.0, MENU_START_Y + i * OBJECT_SPACING + 10.0);

	}



	updateColors();

	pressEnter.setFont(font);
	pressEnter.setString("PRESS ENTER TO SELECT");
	pressEnter.setCharacterSize(13);
	pressEnter.setFillColor(sf::Color(255, 188, 0));
	pressEnter.setPosition(282.0, 675.0);

	inputClock.restart();
	blinkClock.restart();


}


Menu::~Menu() {
	delete[] menuObjects;
}

void Menu::update(float dt) {
    menuTime+=dt;
    if (voice.detected()) voiceNotice=1.3f;
    if (voiceNotice>=0 && (voiceNotice-=dt)<0) {manager->setState(new PlayState(SURVIVAL,false,manager,&board));return;}

	if (blinkClock.getElapsedTime().asSeconds() > 0.55) {
		showEnter = !showEnter;
		blinkClock.restart();
	}

	music.setLoop(true);

}

void Menu::render(sf::RenderWindow& window) {
	missionScreen::menuArt(window,menuTime);
    const auto micText = voiceNotice >= 0 ? "Command Detected Successfully" :
        voice.listening() ? "MIC LISTENING  /  Say Valar Morghulis" :
        voice.referenceReady() ? "MIC UNAVAILABLE  /  F2 to retry" : "VOICE CLIP MISSING  /  F2 to retry";
    sf::Text mic(micText, font, 12);
    mic.setPosition(752, 618);
    window.draw(mic);
    if (voice.listening()) {
        sf::RectangleShape meter({240, 5});
        meter.setPosition(752, 645);
        meter.setFillColor({65, 76, 78});
        window.draw(meter);
        meter.setSize({240 * voice.inputLevel(), 5});
        meter.setFillColor({117, 225, 171});
        window.draw(meter);
    }
    window.draw(titleUnderline);
	window.draw(titleText);
	window.draw(strickeForceText);
	window.draw(selectionButton);

	for (int i = 0; i < MENU_COUNT; i++)
		window.draw(menuObjects[i]);

	if (showEnter) window.draw(pressEnter);
}

void Menu::handleInput(sf::RenderWindow& window, float dt) {
    const bool retry = sf::Keyboard::isKeyPressed(sf::Keyboard::F2);
    if (retry && !retryWasDown && voiceNotice < 0) voice.listen("Sprites/ValarMorghulis.wav");
    retryWasDown = retry;
	if (selection == 1 && inputClock.getElapsedTime().asSeconds() >= COOLDOWN && (sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right))) {
		campaignProfile = (campaignProfile + (sf::Keyboard::isKeyPressed(sf::Keyboard::Left) ? 2 : 1)) % 3;
		inputClock.restart();
	}
	const char* profiles[] = {"AMPLIFIED", "FLAT", "NORMAL"};
	pressEnter.setString(selection == 1 ? std::string("LEFT / RIGHT: TERRAIN  ") + profiles[campaignProfile] + "    ENTER: PLAY" : "PRESS ENTER TO SELECT");

	if (inputClock.getElapsedTime().asSeconds() < COOLDOWN)return;

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up)) {
		selection = (selection - 1 + MENU_COUNT) % MENU_COUNT;
		updateColors();
		moveButton();
		inputClock.restart();
	}


	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) {
		selection = (selection + 1) % MENU_COUNT;
		updateColors();
		moveButton();
		inputClock.restart();
	}

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Return)) {

		/*
		over here 0 represents survival mode
		1 represents campaign mode
		2 represents self play mode
		3 represents the leaderboards
		*/

		if (selection == 4) { window.close(); return; }
		if (selection == 3)
		{
			manager->setState(new LeaderboardState(board, manager));
			return;
		}

		if (selection == 0) {
			manager->setState(new PlayState(SURVIVAL, false, manager, &board));
			return;
		}

		if (selection == 1) {
			manager->setState(new PlayState(CAMPAIGN, false, manager, &board, campaignProfile));
			return;
		}

		if (selection == 2) {
			manager->setState(new SelfPlayState(*manager, board));
		}


		inputClock.restart();
	}
	


}

PlayState::PlayState(int m, bool automated, GameStateManager* manager, Leaderboard* board, int profile, unsigned courseSeed)
	: entityManager(new EntityManager()), levelManager(new LevelManager()),
	  playableCharacter(new Marco()), mode(m), currentLevel(0),
	  levelLoaded(true), training(automated), lastBiome(-1), owner(manager), leaderboard(board)
{
	entityManager->useTerrain(levelManager);
	if(!courseSeed)courseSeed=automated?42u:std::random_device{}();
    levelManager->init(mode, mode==SURVIVAL ? 42 : courseSeed, courseSeed);
	levelManager->applyPerlinNoise(LvlProfileMaker::createProfile(profile));
	levelManager->loadLvl(currentLevel);

	const Level& level = *levelManager->getCurrentLvl();
	if (!playableCharacter->tryPlace(level, SCREEN_W / 2, 100))
		playableCharacter->placeOnTerrain(level, SCREEN_W / 2);
	entityManager->add(playableCharacter);
	spawner.seedTrial(courseSeed);
    if(!training) {
        sounds=std::make_unique<MissionSounds>(); sounds->init();
        style.load("profile-schema.csv");
        importedStyle.load("profile-schema.csv");
        style.load(PlayerStyle::dataDirectory()/"fingerprint.csv");style.beginSession();
        encounters.load();
        auto enemy=neat::loadChampion(neat::championPath().parent_path()/"enemy-best-v4.txt");
        useOpponent(enemy?enemy->genome:combat::founder(true));
    }
	spawner.init(entityManager, levelManager->getCurrentLvl());
	spawner.populate(currentLevel);

    spawner.parkVehicles(SCREEN_W/2);
    if(!training)transitionTime=2.65f;


	terminal.init(Renderer::font, SCREEN_W, SCREEN_H, &runtime);
	bindStats();

	scoreTxt.setFont(Renderer::font);
	scoreTxt.setCharacterSize(20);
	scoreTxt.setFillColor(sf::Color(255, 215, 0));
	scoreTxt.setOutlineColor(sf::Color(10, 13, 20));
	scoreTxt.setOutlineThickness(1.f);
	scoreTxt.setPosition(16.f, 12.f);
	scoreTxt.setString("SCORE 000000");

	if (!training && music.openFromFile("Sprites/themeSong1.ogg"))
	{
		music.setLoop(true);
		music.play();
	}
}

PlayState::~PlayState()
{
    if(!training){style.save(PlayerStyle::dataDirectory()/"fingerprint.csv");encounters.save();}
    delete entityManager;delete levelManager;
}

void PlayState::summon(bool ghost)
{
    if(!ghost && ((mode==SURVIVAL && fusionUsed) || fusionCooldown>0 || std::popcount(unsigned(fusionMask))<2)){
        message("Fusion needs 2-4 fighters and an available charge");return;
    }
    for(int i=0;i<entityManager->getCount();++i) {
        auto* e=entityManager->getEntity(i);if(e->getType()==(ghost?91:90))e->setActive(false);
    }
    auto* ally=new Wingman(ghost);ally->selectTeam(fusionMask);
    ally->placeOnTerrain(*levelManager->getCurrentLvl(),controlledActor().getX()-52);entityManager->add(ally);
    if(!ghost){fusionUsed=true;fusionCooldown=mode==CAMPAIGN?180.f:0;message("Fusion companion deployed");}
    else message("Imported ghost deployed");
}
void PlayState::updateAllies(float dt)
{
    for(int i=0;i<entityManager->getCount();++i) {
        auto* ally=dynamic_cast<Wingman*>(entityManager->getEntity(i));if(!ally||!ally->isActive())continue;
        Entity* nearest=nullptr;int distance=100000;
        for(int j=0;j<entityManager->getCount();++j){auto* e=entityManager->getEntity(j);int d=std::abs(e->getX()-ally->getX());if(e->isActive() && e->isEnemy() && e->dormant<=0 && d<distance){distance=d;nearest=e;}}
        ally->command(controlledActor(),nearest,ally->getType()==91?&importedStyle:nullptr,dt);
    }
}

void PlayState::bindStats()
{
    runtime.regField("HEALTH", &playableCharacter->getHealth());
    runtime.regField("LIVES", &playableCharacter->lives);
    runtime.regField("GRENADES", &playableCharacter->grenades);
    runtime.regField("AMMO", &playableCharacter->ammoField());
    runtime.regField("SCORE", &entityManager->scoreField());
}

bool PlayState::switchSoldier()
{
    PlayerSoldier* previous = playableCharacter;
    const int slot = previous->getType();
    for (int step = 1; step < 4; ++step) {
        const int next = (slot + step) % 4;
        auto& soldier = reserves[next];
        if (!soldier) {
            switch (next) {
            case 0: soldier = std::make_unique<Marco>(); break;
            case 1: soldier = std::make_unique<Tarma>(); break;
            case 2: soldier = std::make_unique<Eri>(); break;
            case 3: soldier = std::make_unique<Fiolina>(); break;
            }
            if (developer) soldier->grantArsenal();
        }
        if (soldier->lives <= 0) continue;
        playableCharacter = soldier.release();
        playableCharacter->invincible = developer;
        playableCharacter->triggerHeld = false;
        playableCharacter->setFacing(previous->isFacingRight());
        const Level& level = *levelManager->getCurrentLvl();
        if (playableCharacter->tryPlace(level, previous->getX(), previous->getY() + previous->getH() - playableCharacter->getH()))
            playableCharacter->setVel(previous->getSpeedX(), previous->getSpeedY());
        else playableCharacter->placeOnTerrain(level, previous->getX());
        entityManager->detach(previous);
        reserves[slot].reset(previous);
        entityManager->add(playableCharacter);
        bindStats();
        return true;
    }
    return false;
}

void PlayState::endRun(bool won)
{
    if (ended) return;
    ended = true;
    if(!training)encounters.finish(entityManager->getScore());
    if (won && !tookDamage) entityManager->scoreField() += 5000;
    score = entityManager->getScore();
    if (owner && leaderboard) {
        leaderboard->beginNameEntry(score, mode == SURVIVAL ? "SURVIVAL" : "CAMPAIGN",
            std::min(currentLevel + 1, MAX_LEVELS), won && !tookDamage);
        owner->setState(new LeaderboardState(*leaderboard, owner));
    }
}

void PlayState::handleEvent(const sf::Event& event)
{
    if (event.type == sf::Event::LostFocus) {
        grenadeRequested = false;
        fireRequested = false;
        keys[sf::Keyboard::X] = false;
        keys[sf::Keyboard::G] = false;
    }
    if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::X)
        keys[sf::Keyboard::X] = false;
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::X) {
        // Even a tap that ends between two simulation ticks must reach the soldier.
        if (!keys[sf::Keyboard::X] && !help && !terminal.isOpen() && !timeline.reversing() && transitionTime<=0 && !ended)
            fireRequested = true;
        keys[sf::Keyboard::X] = true;
    }
    if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::G)
        keys[sf::Keyboard::G] = false;
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::G) {
        if (!keys[sf::Keyboard::G] && !help && !terminal.isOpen() && !timeline.reversing() && transitionTime<=0 && !ended)
            grenadeRequested = true;
        keys[sf::Keyboard::G] = true;
    }
    if (timeline.reversing() || transitionTime > 0 || ended) return;
    const bool wasOpen = terminal.isOpen();
    if (!wasOpen && !developer && event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::D) {
        developer = playableCharacter->invincible = true;
        playableCharacter->grantArsenal();
        for (auto& soldier : reserves) if (soldier) soldier->grantArsenal();
    }
    bindStats();
    terminal.handleEvent(event, msClock.getElapsedTime().asMilliseconds());
    if (playableCharacter->reserveAmmo > 0) {
        const int rounds = playableCharacter->reserveAmmo;
        playableCharacter->addWeapon(new HeavyMachineGun(0));
        playableCharacter->ammoField() = rounds;
        playableCharacter->reserveAmmo = 0;
        bindStats();
    }
    if (wasOpen && !terminal.isOpen()) keys[sf::Keyboard::Escape] = true;
}

void PlayState::handleInput(sf::RenderWindow& window, float dt)
{
    const bool grenade = grenadeRequested;
    grenadeRequested = false;
    const bool fire = fireRequested || sf::Keyboard::isKeyPressed(sf::Keyboard::X);
    fireRequested = false;
    const bool rewind=sf::Keyboard::isKeyPressed(sf::Keyboard::R);
    const bool branch=sf::Keyboard::isKeyPressed(sf::Keyboard::F7);
    if (!terminal.isOpen()) {
        if (rewind && !rewindWasDown)checkpointAge=0;
        if (rewind && !rewindWasDown) timeline.rewind();
        if (branch && !branchWasDown && !timeline.reversing()) timeline.switchBranch(*this,sf::Keyboard::isKeyPressed(sf::Keyboard::LShift));
    }
    rewindWasDown=rewind; branchWasDown=branch;
    if (timeline.reversing() || transitionTime>0) return;
    bool esc=sf::Keyboard::isKeyPressed(sf::Keyboard::Escape);
    bool leave=esc && !keys[sf::Keyboard::Escape];keys[sf::Keyboard::Escape]=esc;
    if (!terminal.isOpen() && owner && leaderboard && leave) {
        owner->setState(new Menu(owner, *leaderboard));
        return;
    }
	const bool change = sf::Keyboard::isKeyPressed(sf::Keyboard::Z);
	changeRequested = change && !changeWasDown && !terminal.isOpen();
	changeWasDown = change;

	if (terminal.isOpen())
	{
		playableCharacter->getInVehicle() = false;
		if (playableCharacter->isActive())
			playableCharacter->setVel(0, playableCharacter->getSpeedY());
		for (int i = 0; i < entityManager->getCount(); ++i)
		{
			auto* vehicle = dynamic_cast<Vehicle*>(entityManager->getEntity(i));
			if (vehicle && vehicle->getOccupier()) vehicle->setVel(0, 0);
		}
		return;
	}

    auto edge = [&](sf::Keyboard::Key key) {
        bool down=sf::Keyboard::isKeyPressed(key), result=down && !keys[key];
        keys[key]=down; return result;
    };
    if(edge(sf::Keyboard::F3) && sounds) message("Effects volume "+std::to_string(sounds->cycleVolume())+"%");
    if(edge(sf::Keyboard::F1))help=!help;
    if(edge(sf::Keyboard::F6)){autoTime=15;decisionTime=0;message("Reflex autopilot: 15 seconds");}
    if(edge(sf::Keyboard::F8)){auto path=chooseFingerprint(true);if(!path.empty())message(style.save(path)?"Player fingerprint saved":"Could not save fingerprint");}
    if(edge(sf::Keyboard::F9)){auto path=chooseFingerprint(false);if(!path.empty()){if(importedStyle.load(path))summon(true);else message("Invalid fingerprint CSV");}}
    for(int i=0;i<4;++i)if(edge(static_cast<sf::Keyboard::Key>(sf::Keyboard::Num1+i))) {fusionMask^=1<<i;message("Fusion team mask: "+std::to_string(fusionMask));}
    if(edge(sf::Keyboard::F))summon(false);
    if(edge(sf::Keyboard::H) && playableCharacter->getType()!=2) {playableCharacter->fireBombSelected=!playableCharacter->fireBombSelected;message(playableCharacter->fireBombSelected?"Fire bombs selected":"Hand grenades selected");}
    if(help)return;
    const bool power=edge(sf::Keyboard::V), cycle=edge(sf::Keyboard::C);
    const bool accept=edge(sf::Keyboard::E), keep=sf::Keyboard::isKeyPressed(sf::Keyboard::Q);
    if (grenade && (playableCharacter->isActive() || controlledActor().getType()==60)) {
        if (playableCharacter->isActive() && playableCharacter->form == 30)
            message("Mummy form: knife only");
        else if (playableCharacter->selectedGrenades() == 0)
            message(playableCharacter->getType()!=2 && (playableCharacter->grenades || playableCharacter->fireBombs)
                    ? "Empty - press H to switch grenades" : "Out of grenades - collect a supply crate");
    }
    playableCharacter->extraControls(grenade && playableCharacter->isActive(),power,cycle && playableCharacter->isActive(),accept,keep);
    if (auto* mount=dynamic_cast<Vehicle*>(&controlledActor())) {
        if (mount->hasAirTurret() && sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
            const auto pointer = window.mapPixelToCoords(sf::Mouse::getPosition(window));
            mount->aimFlyer(pointer.x + levelManager->getCamX() - mount->getX() - mount->getW()*.5f,
                            pointer.y + levelManager->getCamY() - mount->getY() - mount->getH()*.5f);
        }
        if(cycle) mount->missileMode=(mount->missileMode+1)%3;
    }
    const auto sensors=observe();
    lastInput={};
    lastInput.movement=float(int(sf::Keyboard::isKeyPressed(sf::Keyboard::Right))-int(sf::Keyboard::isKeyPressed(sf::Keyboard::Left)));
    lastInput.jump=sf::Keyboard::isKeyPressed(sf::Keyboard::Up);lastInput.shoot=fire;
    lastInput.knife=sf::Keyboard::isKeyPressed(sf::Keyboard::K);lastInput.grenade=grenade;lastInput.swap=cycle;
    lastInput.aim=playableCharacter->aim;lastInput.weapon=playableCharacter->weaponKind();lastInput.mounted=controlledActor().isVehicle();
    lastInput.health=sensors[neat::Health];lastInput.threat=sensors[neat::ShotPresent]!=0;
    lastInput.enemyDistance=sensors[neat::EnemyPresent]?std::abs(sensors[neat::EnemyX])*SCREEN_W:2000;
    lastInput.biome=levelManager->getBiomeAt(controlledActor().getX());
    lastInput.cover=sensors[neat::TerrainRight]<-.2f || sensors[neat::TerrainLeft]<-.2f;
    lastInput.ground=controlledActor().isOnGround();lastInput.ammo=playableCharacter->getAmmo();
    lastInput.lifeCount=livesRemaining();lastInput.grenadeStock=playableCharacter->grenades;lastInput.stage=currentLevel;
    lastInput.screenX=std::clamp(float(controlledActor().getX()-levelManager->getCamX())/SCREEN_W,0.f,1.f);
    lastInput.altitude=std::clamp(1.f-float(controlledActor().getY())/(LEVEL_H*BLOCK_SIZE),0.f,1.f);
    lastInput.score=score;lastInput.checkpointAge=checkpointAge;
    int nearest=SCREEN_W;
    for(int i=0;i<entityManager->getCount();++i){
        Entity* e=entityManager->getEntity(i);if(!e->isActive()||e->reserved||e->dormant>0)continue;
        int distance=std::abs(e->getX()-controlledActor().getX());
        if(e->isEnemy() && distance<SCREEN_W/2){++lastInput.nearby;
            if(distance<nearest){nearest=distance;lastInput.enemyType=e->getType();lastInput.boss=e->isBoss();}}
        if(distance<85){lastInput.prisoner|=e->getType()==299 && !e->getIsFree();lastInput.supply|=e->getType()==300;}
    }
    if(autoTime>0){
        autoTime-=dt;decisionTime-=dt;
        if(decisionTime<=0){autoInput=style.imitate(sensors[neat::EnemyX]*SCREEN_W,lastInput.threat);decisionTime=.12f;}
        if(auto* mount=dynamic_cast<Vehicle*>(&controlledActor()))mount->applyPilotControls(int(autoInput.movement),-int(autoInput.jump),autoInput.shoot,false);
        else {playableCharacter->equipKind(autoInput.weapon); playableCharacter->aim=autoInput.aim;playableCharacter->applyControls(int(autoInput.movement),autoInput.jump,autoInput.shoot,autoInput.knife,false);if(autoInput.grenade)playableCharacter->throwGrenade();}
    } else {
        if(auto* vehicle=dynamic_cast<Vehicle*>(&controlledActor()))vehicle->handleInput(dt);
        else playableCharacter->handleInput(fire);
        if (auto* flyer=dynamic_cast<Vehicle*>(&controlledActor()); flyer && flyer->hasAirTurret()) {
            lastInput.shoot |= sf::Mouse::isButtonPressed(sf::Mouse::Left);
            auto direction=flyer->gunDirection();
            lastInput.aim=std::atan2(-direction.y,std::abs(direction.x))*float(180./PI);
        }
        style.observe(lastInput);
    }
    if (grenade)
        if (auto* vehicle=dynamic_cast<Vehicle*>(&controlledActor())) vehicle->launchMissile();

}

int PlayState::enemyKills() const {
    int total=0;
    for(int kind:{25,26,27,28,29,30,31,33,34,70,71,72,80,81,82}) total+=entityManager->killCount(kind);
    return total;
}

int PlayState::campaignProgress() const {
    int credit=0;
    for(int type:{25,26,27,28,29,30,31,32})credit+=std::min(5,entityManager->killCount(type));
    for(int type:{70,71,72})credit+=std::min(3,entityManager->killCount(type));
    return credit;
}

int PlayState::livesRemaining() const {
    int lives=playableCharacter->lives;
    for(int s=0;s<4;++s)if(s!=playableCharacter->getType())lives+=reserves[s]?reserves[s]->lives:2;
    return lives;
}

PlayerSoldier* PlayState::getPlayerSoldier() { return playableCharacter; }

void PlayState::update(float dt)
{
	if (!training && timeline.reversing()) { if(sounds) sounds->pause(); timeline.stepBack(*this); return; }
    if(transitionTime>0) {
        transitionTime=std::max(0.f,transitionTime-dt);
        if(transitionTime==0 && finishedCard){endRun(true);return;}
        if(transitionTime>0 && lastBiome>=0){ if(sounds) sounds->pause(); return; }
    }
    if (terminal.isOpen()) { terminal.update(dt); if(sounds) sounds->pause(); return; }
    if (ended || help) { if(sounds) sounds->pause(); return; }
    checkpointAge+=dt;
    for (auto& reserve : reserves)
        if (reserve) reserve->advanceCombatTimers(dt);
    fusionCooldown=std::max(0.f,fusionCooldown-dt);noticeTime-=dt;
    updateAllies(dt);
    if (!training) {
        encounters.observe(lastInput,dt,score,mode==SURVIVAL?controlledActor().getX()>LEVEL_W*BLOCK_SIZE/2:score>=1000);
        spawner.adapt(encounters.predicted(),encounters.currentState(),encounters.lowerReward(score),encounters.rememberedThreat(lastInput,float(controlledActor().getX())),encounters.disrupt());
    }
    const bool groundedBefore=controlledActor().isOnGround();
    const int previousX=controlledActor().getX(), previousId=controlledActor().entityId;
    const int oldHP = playableCharacter->getHealth();
    if(playableCharacter->getHealth()<=0 && playableCharacter->isActive())playableCharacter->setActive(false);
    if(auto* armor=dynamic_cast<Vehicle*>(&controlledActor());armor && armor->getDamageState()!=HEALTHY)tookDamage=true;
    if(!playableCharacter->isActive() && controlledActor().isVehicle()) {playableCharacter->immunity=std::max(0.f,playableCharacter->immunity-dt);playableCharacter->power=std::max(0.f,playableCharacter->power-dt);}
    levelManager->update(dt);
	entityManager->update(dt, levelManager->getCurrentLvl());
    const auto& pickup = entityManager->pickups;
    if (pickup.crates) bindStats();
    if (!training && (pickup.food || pickup.crates || pickup.rescued)) {
        std::string text;
        if (pickup.rescued) text += "POW rescued   ";
        if (pickup.food) text += "Food +" + std::to_string(pickup.food) + "   ";
        if (pickup.crates) {
            if (playableCharacter->weaponKind()==0) text += "Weapon stored [C]   ";
            else {
                text += gunNames[playableCharacter->weaponKind()];
                text += " " + std::to_string(playableCharacter->getAmmo()) + " rounds   ";
            }
            if (pickup.grenades) text += "Grenades +" + std::to_string(pickup.grenades) + "   ";
            if (pickup.fireBombs) text += "Fire bombs +" + std::to_string(pickup.fireBombs);
        }
        message(std::move(text));
    }
	spawner.update(dt, controlledActor().getX());
	entityManager->cleanup(playableCharacter);

    if (playableCharacter->getHealth() < oldHP) tookDamage = true;
    if (!playableCharacter->isActive() && !controlledActor().isVehicle()) {
        if(!training)encounters.death(lastInput, float(playableCharacter->getX()));
        if (--playableCharacter->lives > 0) {
            playableCharacter->revive();
            playableCharacter->immunity = 2.f;
            message("Life lost");
            playableCharacter->placeOnTerrain(*levelManager->getCurrentLvl(), playableCharacter->getX());
        } else if (!switchSoldier()) { endRun(false); return; }
        else playableCharacter->immunity=2.f;
    } else if (playableCharacter->isActive() && changeRequested) switchSoldier();
    changeRequested = false;

    if (levelLoaded) {
        const auto& level=*levelManager->getCurrentLvl();
        bool clear=level.isBossLvl ? spawner.bossCleared() : level.generator ? spawner.campaignQuota() : false;
        if (!spawner.wavesRemaining() && !level.generator && !level.isBossLvl && controlledActor().getX()+controlledActor().getW() >= level.width*BLOCK_SIZE-BLOCK_SIZE) {
            clear=true;
            for(int i=0;i<entityManager->getCount();++i)
                if(entityManager->getEntity(i)->isActive() && entityManager->getEntity(i)->isEnemy()) {clear=false;break;}
        }
        if (clear) {
            clearedStage=currentLevel+1;
            if(level.isBossLvl) {
                currentLevel=MAX_LEVELS;
                if(training)endRun(true);else {finishedCard=true;transitionTime=2.65f;}
                return;
            }
            if(!training)transitionTime=2.65f;
            entityManager->scoreField()+=mode==CAMPAIGN ? 3000 : 1000;
            fusionUsed=false;checkpointAge=0;
            currentLevel=mode==CAMPAIGN ? MAX_LEVELS-1 : currentLevel+1;
            if(auto* mounted=dynamic_cast<Vehicle*>(&controlledActor())) mounted->exitVehicle();
            for(int i=0;i<entityManager->getCount();++i)
                if(entityManager->getEntity(i)!=playableCharacter) entityManager->getEntity(i)->setActive(false);
            entityManager->cleanup(playableCharacter); entityManager->clearShots();
            levelManager->loadLvl(currentLevel);
            auto* next=levelManager->getCurrentLvl();
            playableCharacter->placeOnTerrain(*next,100);
            levelManager->scrollCamera(-levelManager->getCamX(),-levelManager->getCamY());
            spawner.init(entityManager,next); spawner.populate(currentLevel); spawner.parkVehicles(160);
        }
    }

	const auto actorBody=controlledActor().getBounds();
    const bool submerged=levelManager->getCurrentLvl()->getBlock(int(std::floor((actorBody.x+actorBody.width*.5f)/BLOCK_SIZE)),(actorBody.y+actorBody.height/2)/BLOCK_SIZE)==BLOCK_WATER;
    if(!training){
        music.setUnderwater(submerged);
        auto& actor=controlledActor();
        if (previousId==actor.entityId && actor.isPlayer() && !entityManager->soundEvents[size_t(SoundCue::PlayerDown)]) {
            if (groundedBefore && !actor.isOnGround() && actor.getSpeedY()<0) entityManager->cue(SoundCue::Jump);
            if (!groundedBefore && actor.isOnGround()) entityManager->cue(SoundCue::Land);
            if (actor.isOnGround()) {
                footTravel += std::min(8,std::abs(actor.getX()-previousX));
                if (footTravel>=39.f) {
                    footTravel-=39.f;
                    const int col=int(std::floor((actor.getX()+actor.getW()*.5f)/BLOCK_SIZE));
                    const int foot=(actor.getY()+actor.getH()-1)/BLOCK_SIZE;
                    const auto& map=*levelManager->getCurrentLvl();
                    entityManager->cue(map.getBlock(col,foot)==BLOCK_WATER ? SoundCue::WaterStep :
                        map.getBiomeAt(col)==BIOME_AERIAL || map.getBlock(col,foot+1)==BLOCK_INDESTRUCTIBLE ?
                        SoundCue::RockStep : SoundCue::SoilStep);
                }
            } else footTravel=0;
        }
        const auto* mount = dynamic_cast<const Vehicle*>(&actor);
        sounds->update(dt,entityManager->soundEvents,submerged,levelManager->isRaining(),mount && mount->hasAirTurret());
    }
    if(training && !levelManager->getCurrentLvl()->generator){
        const auto body=controlledActor().getBounds();
        if(body.x+body.width>=levelManager->getCurrentLvl()->width*BLOCK_SIZE-BLOCK_SIZE)searchDirection=-1;
        if(body.x<=BLOCK_SIZE)searchDirection=1;
    }
    const int screenX = controlledActor().getX() - levelManager->getCamX();
	levelManager->scrollCamera(screenX - std::clamp(screenX, 200, 900), controlledActor().getY() - levelManager->getCamY() - SCREEN_H / 2);

    biomeFade=std::max(0.f,biomeFade-dt);
    refreshBackdrop();


	const int nextScore = entityManager->getScore();
	if (nextScore != score)
	{
		score = nextScore;
		char display[32];
		std::snprintf(display, sizeof(display), "SCORE %06d", score);
		scoreTxt.setString(display);
	}
    if(!training)timeline.capture(*this);
}

void PlayState::refreshBackdrop()
{
	const int biome = levelManager->getBiomeAt(levelManager->getCamX() + SCREEN_W / 2);
	if (biome != lastBiome)
	{
		if(lastBiome>=0){previousA=bgA;previousB=bgB;biomeFade=.55f;}
        lastBiome = biome;
		static const char* paths[]={"Sprites/level1Biome1.png","Sprites/level1Biome2.png","Sprites/level1biome3.png"};
        const sf::Texture& texture = gameTexture(paths[biome]);
		const auto size = texture.getSize();
		if (size.x != 0 && size.y != 0)
		{
			const int trim = biome == BIOME_AQUATIC ? 4 : 0; // Remove the source image's bright edge pixels.
			const sf::IntRect frame(0, trim, static_cast<int>(size.x), static_cast<int>(size.y) - 2 * trim);
			const float scale = std::max(float(SCREEN_H) / frame.height, float(SCREEN_W) / frame.width);
			bgA.setTexture(texture);
			bgB.setTexture(texture);
			bgA.setTextureRect(frame);
			bgB.setTextureRect(frame);
			bgA.setScale(scale, scale);
			bgB.setScale(scale, scale);
		}
	}

	const float backgroundWidth = bgA.getGlobalBounds().width;
	if (backgroundWidth > 0)
	{
		const float travel = levelManager->getCamX() * 0.5f;
		const float offset = travel - std::floor(travel / backgroundWidth) * backgroundWidth;
		const bool reflected = static_cast<int>(std::floor(travel / backgroundWidth)) % 2 != 0;
		const float scale = bgA.getScale().y;
		bgA.setScale(reflected ? -scale : scale, scale);
		bgB.setScale(reflected ? scale : -scale, scale);
		bgA.setPosition((reflected ? backgroundWidth : 0.f) - offset, 0);
		bgB.setPosition((reflected ? backgroundWidth : 2 * backgroundWidth) - offset, 0);
	}

}

void PlayState::render(sf::RenderWindow& window) {
	window.draw(bgA);
	window.draw(bgB);
    if(biomeFade>0) {
        sf::Color overlay(255,255,255,sf::Uint8(255*std::clamp(biomeFade/.55f,0.f,1.f)));
        previousA.setColor(overlay);previousB.setColor(overlay);window.draw(previousA);window.draw(previousB);
    }
    // Lift the dark sky behind the foreground while retaining the original pixel artwork.
    sf::Color upper = lastBiome==BIOME_AQUATIC ? sf::Color(28,88,116,64) :
        lastBiome==BIOME_AERIAL ? sf::Color(53,82,107,67) : sf::Color(117,89,54,49);
    const sf::Vertex haze[] = {{{0,0},upper},{{float(SCREEN_W),0},upper},
        {{0,SCREEN_H*.73f},sf::Color::Transparent},{{float(SCREEN_W),SCREEN_H*.73f},sf::Color::Transparent}};
    window.draw(haze,4,sf::TriangleStrip);
	if (levelManager) levelManager->render();




	if (entityManager && levelManager) entityManager->render(levelManager->getCamX(), levelManager->getCamY());
	spawner.renderMerge(levelManager->getCamX(),levelManager->getCamY());
	if (training) return;

    const auto* hurt=dynamic_cast<const DamagableEntity*>(&controlledActor());
    if(hurt)Renderer::drawDamageOverlay(hurt->getDamageState());
    static const char* names[]={"MARCO","TARMA","ERI","FIO"};
    auto* occupied = dynamic_cast<Vehicle*>(&controlledActor());
    const char* mountName = occupied ? (occupied->getType()==61 ? "FLYER" : occupied->getType()==60 ? "TANK" :
        occupied->getType()==62 ? "MARINER" : "AMPHIBIAN") : "";
    missionScreen::hud(window,names[playableCharacter->getType()],playableCharacter->lives,hurt?hurt->getHealth():playableCharacter->getHealth(),
        hurt?hurt->getMaxHealth():playableCharacter->getMaxHealth(),score,occupied ? mountName : gunNames[playableCharacter->weaponKind()],
        occupied ? -1 : playableCharacter->getAmmo(), occupied && occupied->getType()!=60 ?
        occupied->missiles[occupied->missileSlot()] :
        playableCharacter->selectedGrenades(), playableCharacter->usesFireBomb(),
        objective(),std::min(currentLevel+1,MAX_LEVELS),developer,playableCharacter->saturation);
    if (!occupied) {
        std::string hint;
        if (playableCharacter->form==30)
            hint="MUMMY   KNIFE ONLY [K]   "+std::to_string(int(std::ceil(playableCharacter->transformTime)))+"s";
        else if (playableCharacter->weaponKind()==2)
            hint=playableCharacter->cooldown>0 ? "ROCKET RELOADING" : "TAP X FOR EACH ROCKET";
        if (!hint.empty()) {
            missionScreen::panel(window,354,16,20.f+11.f*hint.size(),32,{11,21,29,225});
            missionScreen::label(window,hint,364,26,11,{248,187,81});
        }
    }
    sf::Text status("",Renderer::font,13);
    if(noticeTime>0 || timeline.reversing() || autoTime>0) {
        status.setPosition(22,107);status.setFillColor(sf::Color(255,220,145));
        status.setString(timeline.reversing()?"REWIND":autoTime>0?"REFLEX  "+std::to_string(int(autoTime)+1)+"s":notice);window.draw(status);
    }
    if(help){
        Renderer::drawRect(140,126,1000,465,sf::Color(11,20,29,244));
        status.setPosition(172,160);status.setCharacterSize(13);
        status.setString("FIELD MANUAL\n\nArrows  move / jump / crouch or fly     W / S  aim     X  fire\nFlyer: W/S rotate 360, I/J/K/L aim, or point and hold left mouse\nK  knife     G  grenade / missile   H  grenade type   V  special power\nTouch food, crates and POWs to collect or rescue\nHold Q for ammo instead of swapping guns   E  enter / exit vehicle\nZ  switch soldier     C  change weapon / missile\n1-4  select fusion members     F  summon\nF6  reflex autopilot     F8  export profile     F9  import ghost\nR  rewind 10 seconds     F7  alternate timeline   Shift+F7  older fork\nD  developer mode     D three times  Urdu terminal\nMummies rise in 3s. Finish them with fire or an explosion.\nShields block frontal bullets. Fire when the soldier turns away.\nF3  effects volume     F1  close manual     Esc  main menu");window.draw(status);
    }
    terminal.render(window);

	if(transitionTime>0)missionScreen::transition(window,clearedStage,currentLevel+1,transitionTime,mode==CAMPAIGN,finishedCard);


}


void GameStateManager::setState(GameState* newState) {
	delete pendingState;
	pendingState = newState;
}


void GameStateManager::handleInput(sf::RenderWindow& window, float dt) {
	if (currentState) currentState->handleInput(window, dt);
}


void GameStateManager::update(float dt) {
	if (currentState) currentState->update(dt);
}

void GameStateManager::applyPending() {
	if (!pendingState) return;
	delete currentState;
	currentState = pendingState;
	pendingState = nullptr;
}

void GameStateManager::render(sf::RenderWindow& window) {
	if (currentState) currentState->render(window);
}

GameStateManager::~GameStateManager() {
	delete pendingState;
	delete currentState;
}

GameStateManager::GameStateManager() : currentState(nullptr) {

}

Game::Game() :window(sf::VideoMode(1280, 720), "Metal Slug"),board("leaderboard.csv"),build(nullptr) {
	window.setFramerateLimit(60);
	Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF");
	board.loadFromFile();
	board.initGraphics("Sprites/ARCADE_N.TTF", window.getSize().x, window.getSize().y);
 stateManager.setState(new Menu(&stateManager, board));
    // apply initial state immediately so currentState is valid before run()
	stateManager.applyPending();
}

void Game::run()
{
	constexpr double tick = 1.0 / 60.0;
	double accumulator = 0;
	clock.restart();

	while (window.isOpen())
	{
		const double elapsed = clock.restart().asMicroseconds() / 1000000.0;
		sf::Event event;
		while (window.pollEvent(event))
		{
			stateManager.handleEvent(event);
			if (event.type == sf::Event::Closed)
				window.close();
			else if (event.type == sf::Event::Resized && event.size.width && event.size.height)
			{
				const float width = static_cast<float>(event.size.width);
				const float height = static_cast<float>(event.size.height);
				const float scale = std::min(width / SCREEN_W, height / SCREEN_H);
				const float viewportWidth = scale * SCREEN_W / width;
				const float viewportHeight = scale * SCREEN_H / height;
				sf::View view(sf::FloatRect(0, 0, SCREEN_W, SCREEN_H));
				view.setViewport({(1.f - viewportWidth) / 2.f, (1.f - viewportHeight) / 2.f,
					viewportWidth, viewportHeight});
				window.setView(view);
			}
		}
		if (!window.isOpen()) break;

		if (window.hasFocus())
		{
			accumulator += std::min(elapsed, 0.25);
			while (accumulator >= tick)
			{
				stateManager.handleInput(window, static_cast<float>(tick));
				if (!window.isOpen()) return;
				stateManager.applyPending();
				stateManager.update(static_cast<float>(tick));
				stateManager.applyPending();
				accumulator -= tick;
			}
		}
		else
		{
			accumulator = 0;
		}

		window.clear(sf::Color(8, 8, 18));
		stateManager.render(window);
		window.display();
	}
}
