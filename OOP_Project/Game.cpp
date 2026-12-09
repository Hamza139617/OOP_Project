#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Game.h"
#include "Renderer.h"
#include "SelfPlay.h"
#include "Soldier.h"
#include "Enemy.h"
#include"Vehicle.h"
#include "Collectible.h"
#include "InteractableObject.h"
#include "SpawnManager.h"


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
	strickeForceText.setString("PERGERINE FALCON STRICKE FORCE");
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
	if (blinkClock.getElapsedTime().asSeconds() > 0.55) {
		showEnter = !showEnter;
		blinkClock.restart();
	}

	music.setLoop(true);

}

void Menu::render(sf::RenderWindow& window) {
	window.draw(titleUnderline);
	window.draw(titleText);
	window.draw(strickeForceText);
	window.draw(selectionButton);

	for (int i = 0; i < MENU_COUNT; i++)
		window.draw(menuObjects[i]);

	if (showEnter) window.draw(pressEnter);
}

void Menu::handleInput(sf::RenderWindow& window, float dt) {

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

		if (selection == 3)
		{
			manager->setState(new LeaderboardState(board, manager));
			return;
		}

		if (selection == 0) {
			manager->setState(new PlayState(0));
			return;
		}

		if (selection == 1) {
			manager->setState(new PlayState(1));
			return;
		}

		if (selection == 2) {
			manager->setState(new SelfPlayState(*manager, board));
		}


		inputClock.restart();
	}
	


}

PlayState::PlayState(int m, bool automated)
	: entityManager(new EntityManager()), levelManager(new LevelManager()),
	  playableCharacter(new Marco()), elapsedMs(0), mode(m), currentLevel(0),
	  levelLoaded(true), training(automated), lastBiome(-1)
{
	levelManager->init(mode, 42);
	levelManager->loadLvl(currentLevel);

	heartTexture.loadFromFile("Sprites/4x upscaled/heart.png");
	biomeTextures[0].loadFromFile("Sprites/level1Biome1.png");
	biomeTextures[1].loadFromFile("Sprites/level1Biome2.png");
	biomeTextures[2].loadFromFile("Sprites/level1biome3.png");

	const Level& level = *levelManager->getCurrentLvl();
	if (!playableCharacter->tryPlace(level, SCREEN_W / 2, 100))
		playableCharacter->placeOnTerrain(level, SCREEN_W / 2);
	entityManager->add(playableCharacter);
	if (training) spawner.seedTrial(42);
	spawner.init(entityManager, levelManager->getCurrentLvl());
	spawner.populate(currentLevel);

	auto* flyer = new slugFlyer();
	if (!flyer->tryPlace(level, SCREEN_W / 4, 100))
		flyer->placeOnTerrain(level, SCREEN_W / 4);
	flyer->setActive(true);
	entityManager->add(flyer);

	auto* tank = new MetalSlug();
	if (!tank->tryPlace(level, SCREEN_W / 2, 100))
		tank->placeOnTerrain(level, SCREEN_W / 2);
	tank->setActive(true);
	entityManager->add(tank);

	termFont.loadFromFile("Sprites/ARCADE_N.TTF");
	terminal.init(termFont, SCREEN_W, SCREEN_H, &runtime);
	runtime.regField("HEALTH", &playableCharacter->getHealth());

	scoreTxt.setFont(termFont);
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

void PlayState::handleInput(sf::RenderWindow&, float dt)
{
	elapsedMs = msClock.getElapsedTime().asMilliseconds();
	terminal.updateInput(dt, elapsedMs);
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

	for (int i = 0; i < entityManager->getCount(); ++i)
	{
		Entity* entity = entityManager->getEntity(i);
		if (!entity->isActive()) continue;

		if (auto* player = dynamic_cast<PlayerSoldier*>(entity))
			player->handleInput();
		else if (auto* vehicle = dynamic_cast<Vehicle*>(entity))
			vehicle->handleInput();
	}
}

PlayerSoldier* PlayState::getPlayerSoldier() { return playableCharacter; }

void PlayState::update(float dt)
{
	levelManager->update(dt);
	entityManager->update(dt, levelManager->getCurrentLvl());
	entityManager->cleanup(playableCharacter);

	if (playableCharacter->isActive() && changeRequested)
	{
		PlayerSoldier* previous = playableCharacter;
		switch ((previous->getType() + 1) % 4)
		{
		case 0: playableCharacter = new Marco(); break;
		case 1: playableCharacter = new Tarma(); break;
		case 2: playableCharacter = new Eri(); break;
		case 3: playableCharacter = new Fiolina(); break;
		}
		const Level& level = *levelManager->getCurrentLvl();
		const int newY = previous->getY() + previous->getH() - playableCharacter->getH();
		if (playableCharacter->tryPlace(level, previous->getX(), newY))
			playableCharacter->setVel(previous->getSpeedX(), previous->getSpeedY());
		else
			playableCharacter->placeOnTerrain(level, previous->getX());
		runtime.regField("HEALTH", &playableCharacter->getHealth());
		entityManager->remove(previous);
		entityManager->add(playableCharacter);
	}

	if (levelLoaded) {

		int enemyCount = 0;

		for (int i = 0; i < entityManager->getCount(); i++) {

			Entity* e = entityManager->getEntity(i);

			if (!e || !e->isActive()) continue;
			if (e->isEnemy()) ++enemyCount;

		}

		if (enemyCount == 0) {

			currentLevel++;
			levelLoaded = false;

			if (currentLevel < MAX_LEVELS) {

				levelManager->loadLvl(currentLevel);
				const Level& level = *levelManager->getCurrentLvl();
				playableCharacter->placeOnTerrain(level, SCREEN_W / 2);
				levelManager->scrollCamera(-levelManager->getCamX(), -levelManager->getCamY());
				for (int i = 0; i < entityManager->getCount(); ++i)
				{
					Entity* entity = entityManager->getEntity(i);
					if (entity->getType() == 60 || entity->getType() == 61)
						entity->placeOnTerrain(level, entity->getType() == 60 ? SCREEN_W / 2 : SCREEN_W / 4);
					if (entity->getType() == 299 || entity->getType() == 300 || entity->getType() == 40)
						entity->setActive(false);
				}
				spawner.init(entityManager, levelManager->getCurrentLvl());
				spawner.populate(currentLevel);
				levelLoaded = true;

			}

		}



	}


	const int screenX = controlledActor().getX() - levelManager->getCamX();
	levelManager->scrollCamera(screenX - std::clamp(screenX, 200, 900), 0);

	const int biome = levelManager->getBiomeAt(levelManager->getCamX() + SCREEN_W / 2);
	if (biome != lastBiome)
	{
		lastBiome = biome;
		const sf::Texture& texture = biomeTextures[biome];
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
		const float offset = std::fmod(travel, backgroundWidth);
		const bool reflected = static_cast<int>(travel / backgroundWidth) % 2 != 0;
		const float scale = bgA.getScale().y;
		bgA.setScale(reflected ? -scale : scale, scale);
		bgB.setScale(reflected ? scale : -scale, scale);
		bgA.setPosition((reflected ? backgroundWidth : 0.f) - offset, 0);
		bgB.setPosition((reflected ? backgroundWidth : 2 * backgroundWidth) - offset, 0);
	}

	terminal.update(dt);

	const int nextScore = entityManager->getScore();
	if (nextScore != score)
	{
		score = nextScore;
		char display[32];
		std::snprintf(display, sizeof(display), "SCORE %06d", score);
		scoreTxt.setString(display);
	}
}

void PlayState::render(sf::RenderWindow& window) {
	window.draw(bgA);
	window.draw(bgB);
	if (levelManager) levelManager->render();




	if (entityManager && levelManager) entityManager->render(levelManager->getCamX(), levelManager->getCamY());
	if (training) return;

	// setting the texsture for the heart

	

	

	const int heartCount = 5;

	Sprite heartSprite[heartCount];

	for (int i = 0; i < heartCount; i++) {

		heartSprite[i].setTexture(heartTexture);
		heartSprite[i].setScale(0.25f, 0.25f);
		heartSprite[i].setPosition(1100 + (35 * i), 30);
		
	}


	if (playableCharacter->isActive()) {



		const int maxHealth = playableCharacter->getMaxHealth();
		const int health = std::clamp(playableCharacter->getHealth(), 0, maxHealth);
		const int k = (health * heartCount + maxHealth - 1) / maxHealth;

		for (int i = 0; i < k; i++) {

			window.draw(heartSprite[i]);

		}

	}

	terminal.render(window);

	window.draw(scoreTxt);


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
