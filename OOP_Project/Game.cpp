#include "Game.h"
#include "Renderer.h"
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
			manager->setState(new PlayState(2));
		}


		inputClock.restart();
	}
	


}

PlayState::PlayState(int m) : mode(m) ,elapsedMs(0){
	

	currentLevel = 0;
	levelLoaded = false;
	lastBiome = -1;

	


	// playstate is initialized over here 

	levelManager = new LevelManager();
	levelManager->init(mode, 42);

	entityManager = new EntityManager();


	heartTexture.loadFromFile("Sprites/4x upscaled/heart.png");

	biomeTextures[0].loadFromFile("Sprites/level1biome1.png");
	biomeTextures[1].loadFromFile("Sprites/level1biome2.png");
	biomeTextures[2].loadFromFile("Sprites/level1biome3.png");

	sf::Vector2u sz = biomeTextures[1].getSize();
	stripWidth = (float)sz.x;
	stripHeight = (float)sz.y;
	stripY = 0.0f;
	scrollSpeed = 100.0f;

	bgA.setTexture(biomeTextures[0]);
	bgB.setTexture(biomeTextures[0]);

	float scaleY = (float)SCREEN_H / stripHeight;
	float scaleX = scaleY;
	bgA.setScale(scaleX, scaleY);
	bgB.setScale(scaleX, scaleY);

	float scaledW = stripWidth * scaleX;
	bgA.setPosition(0.f, 0.f);
	bgB.setPosition(scaledW, 0.f);

	

	music.openFromFile("Sprites/themeSong1.ogg");
	music.play();

	playableCharacter = new Marco();
	playableCharacter->setPos(SCREEN_W / 2, 100);
	entityManager->add(playableCharacter);

	termFont.loadFromFile("Sprites/ARCADE_N.TTF");
	terminal.init(termFont, SCREEN_W, SCREEN_H, &runtime);




	runtime.regField("HEALTH", &playableCharacter->getHealth());


	scoreTxt.setFont(termFont);
	scoreTxt.setCharacterSize(20);
	scoreTxt.setFillColor(sf::Color(255, 215, 0));
	scoreTxt.setPosition(16.f, 12.f);
	scoreTxt.setPosition(16.f, 12.f);
	scoreTxt.setString("SCORE 000000");


	levelManager->loadLvl(currentLevel);
	spawner.init(entityManager, levelManager->getCurrentLvl());
	spawner.init(entityManager, levelManager->getCurrentLvl());
	spawner.populate(currentLevel);
	levelLoaded = true;

	GroundVehicle* metalSlug = new MetalSlug();
	AerialVehicle* flyingSlug = new  slugFlyer();

	flyingSlug->setPos(SCREEN_W / 4, 100);
	flyingSlug->isActive() = true;
	entityManager->add(flyingSlug);

	metalSlug->setPos(SCREEN_W / 2, 100);
	metalSlug->isActive() = true;
	entityManager->add(metalSlug);


	//
	//runtime.regField("HEALTH", &playableCharacter->get());
	//runtime.regField("HEALTH", &playableCharacter->getHealth());
	//runtime.regField("HEALTH", &playableCharacter->getHealth());



	// THIS IS THE GAME LOOP 




}

void PlayState::handleInput(sf::RenderWindow& window, float dt) {

	for (int i = 0; i < entityManager->getCount(); i++) {

		PlayerSoldier* ps = dynamic_cast<PlayerSoldier*>(entityManager->getEntity(i));
		if (ps && ps->isActive()) ps->handleInput();
	}

	for (int i = 0; i < entityManager->getCount(); i++) {
		GroundVehicle* gv = dynamic_cast<GroundVehicle*>(entityManager->getEntity(i));
		if (gv && gv->isActive()) gv->handleInput();
	}

	for (int i = 0; i < entityManager->getCount(); i++) {
		AerialVehicle* gv = dynamic_cast<AerialVehicle*>(entityManager->getEntity(i));
		if (gv && gv->isActive()) gv->handleInput();
	}

	if (playableCharacter && playableCharacter->isActive())
	{
		playableCharacter->handleInput();

	}


}


void PlayState::collision(PlayerSoldier* p)
{
	if (!p || !p->isActive())return;

	bool wasAbove = p->getSpeedY() >= 0;
	float oldvy = p->getSpeedY();
	groundCollision(p);
	if (wasAbove && p->getSpeedY() == 0)
	{
		p->getIsJumping() = false;
	}

	int left = p->getX();
	int right = p->getX() + p->getW()-1;
	int top = p->getY();
	int bottom = p->getY() + p->getH()-1;
	//vertical collision
	/*if (p->getSpeedY() >= 0)
	{
		bool hitGround = isSolidPixel(left + 2, bottom) || isSolidPixel(right - 2, bottom);
		if (hitGround)
		{
			float smoothG = levelManager->getGroundHeight((float)(p->getX() + p->getW() / 2));
			if (bottom >= smoothG)
			{
				int snapY = (int)smoothG - p->getH();
				if (smoothG <= 0)

				{
					int landR = bottom / BLOCK_SIZE;
					snapY = landR * BLOCK_SIZE - p->getH();
				}
				p->setPos(p->getX(), snapY);
				p->setVel(p->getSpeedX(), 0);
				p->getIsJumping() = false;
			}
			
			

		}
	}
	else
	{
		if (isSolidPixel(left + 2, bottom) || isSolidPixel(right - 2, top))
		{
			int upR = top / BLOCK_SIZE;
			int snapY = (upR + 1) * BLOCK_SIZE;
			p->setPos(p->getX(), snapY);
			p->setVel(p->getSpeedX(), 0);
		}
	}*/

	left = p->getX();
	 right = p->getX() + p->getW() - 1;
	 top = p->getY();
	 bottom = p->getY() + p->getH() - 1;
	//horizontal one
	if (p->getSpeedX() > 0)
	{
		bool hitTop = isSolidPixel(right, top + 4);
		bool hitMid = isSolidPixel(right, top + p->getH() / 2);
		bool hitBot = isSolidPixel(right, bottom - 2);
		
		if (hitBot || hitMid || hitTop)
		{
			if (hitBot && !hitMid && !hitTop)
			{
				int stepY = p->getY();
				for (int i = 1; i <= MAX_STEP; i++)
				{
					if (!isSolidPixel(right, bottom - i))
					{
						stepY = p->getY() - i;
						break;
					}
				}
				p->setPos(p->getX(), stepY);
				p->getIsJumping() = false;
			}
			else
			{
				int snapX = (right / BLOCK_SIZE) * BLOCK_SIZE - p->getW();
				p->setPos(snapX, p->getY());
				p->setVel(0, p->getSpeedY());
			}
		}
		/*int midY = p->getY() + p->getH() / 2;
		if (isSolidPixel(right, midY))
		{
			int snapX = (right / BLOCK_SIZE) * BLOCK_SIZE - p->getW();
			p->setPos(snapX, p->getY());
			p->setVel(0, p->getSpeedY());
		}*/

	}
	else if (p->getSpeedX() < 0)
	{
		bool hitTop = isSolidPixel(left, top + 4);
		bool hitMid = isSolidPixel(left, top + p->getH() / 2);
		bool hitBot = isSolidPixel(left, bottom - 2);
		if (hitBot || hitMid || hitTop)
		{
			if (hitBot && !hitMid && !hitTop)
			{
				int stepY = p->getY();
				for (int i = 1; i < MAX_STEP; i++)
				{
					if (!isSolidPixel(left, bottom - i))
					{
						stepY = p->getY() - i;
						break;
					}
				}
				p->setPos(p->getX(), stepY);
				p->getIsJumping() = false;
			}
			else
			{
				int snapX = (left / BLOCK_SIZE+1) * BLOCK_SIZE - p->getW();
				p->setPos(snapX, p->getY());
				p->setVel(0, p->getSpeedY());
			}
		}

	}
	if (p->getX() < 0)p->setPos(0, p->getY());

	if (p->getY() < 0)
	{
		p->setPos(p->getX(), 0);
		p->setVel(p->getSpeedX(), 0);
	}
}

PlayerSoldier* PlayState::getPlayerSoldier() { return playableCharacter; }

void PlayState::groundCollision(Entity* e)
{
	if (!e || !e->isActive())return;
	if (!levelManager || !levelManager->getCurrentLvl())return;
	int left = e->getX();
	int right = e->getX() + e->getW() - 1;
	int top = e->getY();
	int bottom = e->getY() + e->getH() - 1;

	if (e->getSpeedY() >= 0)
	{
		//bool hit = isSolidPixel(left + 2, bottom) || isSolidPixel(right - 2, bottom);
		int colLeft = (left + 2) / BLOCK_SIZE;
		int colCenter = (left + e->getW() / 2) / BLOCK_SIZE;
		int colRight = (right - 2) / BLOCK_SIZE;

		int startR = bottom > 0 ? (bottom - 1) / BLOCK_SIZE : 0;
		int endR = levelManager->getCurrentLvl()->height - 1;

		int solidR = -1;
		for (int i = startR; i <= endR; i++)
		{
			char bleft = levelManager->getCurrentLvl()->getBlock(colLeft, i);
			char bright = levelManager->getCurrentLvl()->getBlock(colRight, i);
			char bcenter = levelManager->getCurrentLvl()->getBlock(colCenter, i);

			bool solidLeft = (bleft == BLOCK_SOLID || bleft == BLOCK_INDESTRUCTIBLE);
			bool solidCenter = (bcenter == BLOCK_SOLID) || (bcenter == BLOCK_INDESTRUCTIBLE);
			bool solidRight = (bright == BLOCK_SOLID || bright == BLOCK_INDESTRUCTIBLE);

			if (solidLeft || solidCenter|| solidRight)
			{
				solidR = i;
				break;
			}
		}
		if (solidR!=-1)
		{
			//int groundR = bottom / BLOCK_SIZE;
			//while (groundR > 0 && isSolidPixel(left + 2, groundR * BLOCK_SIZE - 1))
			//	groundR--;
			int groundPx = solidR * BLOCK_SIZE;

			int snapY = groundPx - e->getH();

			if (bottom >= groundPx)
			{
				//snapY = e->getY();
				e->setPos(e->getX(), snapY);
				e->setVel(e->getSpeedX(), 0);

				GroundVehicle* gv = (GroundVehicle*)e;
				if (gv)gv->setGrounded(true);
			}
			else
			{
				GroundVehicle* gv = (GroundVehicle*)e;
				if (gv)gv->setGrounded(false);
			}
			//e->setPos(e->getX(), snapY);
			//e->setVel(e->getSpeedX(), 0);
		}

	}
	else
	{
		int colLeft = (left + 2) / BLOCK_SIZE;
		int colRight = (right - 2) / BLOCK_SIZE;
		int rowTop = top / BLOCK_SIZE;

		char bLeft = levelManager->getCurrentLvl()->getBlock(colLeft, rowTop);
		char bRight = levelManager->getCurrentLvl()->getBlock(colRight, rowTop);
		bool hitCeil = bLeft == BLOCK_SOLID || bLeft == BLOCK_INDESTRUCTIBLE || bRight == BLOCK_SOLID || bRight == BLOCK_INDESTRUCTIBLE;

		if (hitCeil)
		{
			int snapY = (rowTop + 1) * BLOCK_SIZE;
			e->setPos(e->getX(), snapY);
			e->setVel(e->getSpeedX(), 0);
		}
	}
	/*if (e->getY() + e->getH() > SCREEN_H + levelManager->getCamY() - e->getH())
	{
		e->setPos(e->getX(), SCREEN_H + levelManager->getCamY() - e->getH());
		e->setVel(e->getSpeedX(), 0);
	}*/
	if (e->getY() < 0)
	{
		e->setPos(e->getX(), 0);
		e->setVel(e->getSpeedX(), 0);
	}
}

bool  PlayState::isSolidPixel(int px, int py)
{
	if (!levelManager || !levelManager->getCurrentLvl())
	{
		return false;
	}
	int col = px / BLOCK_SIZE;
	int row = py / BLOCK_SIZE;
	char b = levelManager->getCurrentLvl()->getBlock(col, row);
	return b == BLOCK_SOLID || b == BLOCK_INDESTRUCTIBLE;
}
void PlayState::update(float dt) {


	float scaledWidth = bgA.getScale().x * stripWidth;
	/*if (playableCharacter->getSpeedY() > 0)
	{
		playableCharacter->getIsJumping() = true;
	}*/

	int screenPX = playableCharacter->getX() - levelManager->getCamX();

	if (screenPX >= 900  ) {

		

		if (playableCharacter->getMovingRight()  ) { // work on the camera y one 
			bgA.move(-scrollSpeed * dt, 0.0);
			bgB.move(-scrollSpeed * dt, 0.0);

		

			levelManager->scrollCamera((int)(scrollSpeed * dt), 0);
			playableCharacter->getX() += (int)(scrollSpeed * dt);
		}

		playableCharacter->getRightEdge() = true;

	}
	else {
		playableCharacter->getRightEdge() = false;
	}
		
		if (screenPX <= 200 ) {

		if (playableCharacter->getMovingLeft() && levelManager->getCamX() > 0 ) {
			bgA.move(scrollSpeed * dt, 0.0);
			bgB.move(scrollSpeed * dt, 0.0);
			levelManager->scrollCamera(-(int)(scrollSpeed * dt), 0);
			playableCharacter->getLeftEdge() = true;
			playableCharacter->getX() -= (int)(scrollSpeed * dt);

		}
		

		
		
	}else {
			playableCharacter->getLeftEdge() = false;
		}

		if (playableCharacter->getX() <= 100) playableCharacter->getLeftEdge() = true;


	if (bgA.getPosition().x + scaledWidth <= 0) {
		bgA.setPosition(bgB.getPosition().x + scaledWidth, 0.0);
	}

	if (bgB.getPosition().x + scaledWidth <= 0) {
		bgB.setPosition(bgA.getPosition().x + scaledWidth, 0.0);
	}

	playableCharacter->getX();
	if (levelManager) levelManager->update(dt);
	if (entityManager) entityManager->update(dt);




	for (int i = 0; i < entityManager->getCount(); i++)
	{
		Entity* e = entityManager->getEntity(i);
		if (e && e->isActive() && e != playableCharacter)
			groundCollision(e);
	}
	

	if (playableCharacter && playableCharacter->isActive())
	{
		collision(playableCharacter);
	}
	if (playableCharacter->getChange()) { 
		playableCharacter->setActive(false);

		int value = playableCharacter->getType();

		value = (value + 1) % 4;

		if (value == 0) {
			// for marco 

			playableCharacter = new Marco();

		}
		else if (value == 1) {
			// space for tarma 

			playableCharacter = new Tarma();


		}
		else if (value == 2) {
			// space for eri 

			playableCharacter = new Eri();

		}
		else if (value == 3) {
			// space for fiolina 

			playableCharacter = new Fiolina();
		}

		
		playableCharacter->setPos(SCREEN_W / 2, 100);
		entityManager->add(playableCharacter);
	
	playableCharacter->getChange() = false;
	}


	if (levelLoaded) {

		int enemyCount = 0;

		for (int i = 0; i < entityManager->getCount(); i++) {

			Entity* e = entityManager->getEntity(i);

			if (!e || !e->isActive()) continue;
			int t = e->getType();

			bool isActualEnemy = (t >= 25 && t <= 30) || t == 70;
			if (isActualEnemy) enemyCount++;

		}

		if (enemyCount == 0) {

			currentLevel++;
			levelLoaded = false;

			if (currentLevel < MAX_LEVELS) {

				levelManager->loadLvl(currentLevel);
				spawner.init(entityManager, levelManager->getCurrentLvl());
				spawner.populate(currentLevel);
				levelLoaded = true;

			}

		}



	}


	int midCamX = levelManager->getCamX() + SCREEN_W / 2;
	int biome = levelManager->getBiomeAt(midCamX);

	if (biome != lastBiome) {




		lastBiome = biome;

	sf:; Texture& newTex = biomeTextures[biome];

		sf::Vector2u sz = newTex.getSize();

		if (sz.x > 0 && sz.y > 0) {
			stripWidth = (float)sz.x;
			stripHeight = (float)sz.y;

			float  scaleY = (float)SCREEN_H / stripHeight;
			float  scaleX = scaleY;

			if (stripWidth * scaleX < (float)SCREEN_W) {
				scaleX = (float)SCREEN_W / stripWidth;
				scaleY = scaleX;

			}

			bgA.setTexture(newTex);
			bgB.setTexture(newTex);
			bgA.setColor(sf::Color::White);
			bgB.setColor(sf::Color::White);
			bgA.setScale(scaleX, scaleY);
			bgB.setScale(scaleX, scaleY);

			float scaledW = stripWidth * scaleX;

			bgA.setPosition(0.f, 0.f);
			bgB.setPosition(scaledW, 0.f);
		}
	}

		

	
	elapsedMs = (long)msClock.getElapsedTime().asMilliseconds();
	terminal.updateInput(dt, elapsedMs);
	terminal.update(dt);

	music.setLoop(true);

	// write the entity manager score undertaking 

	score = entityManager->getScore();



	char buf[16];
	int s = score;

	for (int i = 5; i >= 0; i--) {

		buf[i] = '0' + (s % 10);
		s /= 10;


	}
	buf[6] = '\0';

	char display[16];
	display[0] = 'S';
	display[1] = 'C';
	display[2] = 'O';
	display[3] = 'R';
	display[4] = 'E';
	display[5] = ' ';

	for (int i = 0; i < 6; i++) display[6 + i] = buf[i];
	display[12] = '\0';
	scoreTxt.setString(display);
	int offset = 7;

	for (int i = 0; i < 6; i++) display[offset + i] = buf[i];
	display[offset + 6] = '\0';
	scoreTxt.setString(display);

}

void PlayState::render(sf::RenderWindow& window) {
	window.draw(bgA);
	window.draw(bgB);
	if (levelManager) levelManager->render();


	window.draw(scoreTxt);


	if (entityManager && levelManager) entityManager->render(levelManager->getCamX(), levelManager->getCamY());

	// setting the texsture for the heart

	

	

	int heartX;
	int heartY;

	float heartImageWidth = 115;
	float heartImageHeight = 198;

	const	int heartCount = 5;

	Sprite heartSprite[heartCount];

	for (int i = 0; i < heartCount; i++) {

		heartSprite[i].setTexture(heartTexture);
		heartSprite[i].setScale(0.25f, 0.25f);
		heartSprite[i].setPosition(1100 + (35 * i), 30);
		
	}


	if (playableCharacter->isActive()) {



		int k = (playableCharacter->getHealth() / 200);

		if (k < 0) k = 0;
		if (k > 5) k = 5;

		for (int i = 0; i < k; i++) {

			window.draw(heartSprite[i]);

		}

	}

	terminal.render(window);

	window.draw(scoreTxt);


}


void GameStateManager::setState(GameState* newState) {
	// original immediate deletion behavior retained to match header
	delete currentState;
	currentState = newState;
}


void GameStateManager::handleInput(sf::RenderWindow& window, float dt) {
	if (currentState) currentState->handleInput(window, dt);
}


void GameStateManager::update(float dt) {
	if (currentState) currentState->update(dt);
}

void GameStateManager::applyPending() {
	// no-op: pendingState support removed in header
}

void GameStateManager::render(sf::RenderWindow& window) {
	if (currentState) currentState->render(window);
}

GameStateManager::~GameStateManager() {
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

void Game::run() {

	while (window.isOpen()) {
		float dt = clock.restart().asSeconds();
		sf::Event event;

		while (window.pollEvent(event)) {
			if (event.type == sf::Event::Closed) window.close();

		}

		stateManager.handleInput(window, dt);
		stateManager.update(dt);
	
		stateManager.applyPending();

		window.clear(sf::Color(8, 8, 18));

		stateManager.render(window);
		window.display();  // usd for the purpose of deplaying 
	}


	return;
}