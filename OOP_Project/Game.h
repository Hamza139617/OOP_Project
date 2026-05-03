#pragma once

class GameStateManager;
class Survival;
class Campaign;
class SelfPlay;

class PlayState {

private:



public:


};

class GameState {

public:
	virtual void handleInput(sf::RenderWindow& window, float dt) = 0;
	virtual void update(float dt) = 0;
	virtual void render(sf::RenderWindow& window) = 0;



	virtual ~GameState() {}


public:


};

class Menu : public GameState {

private:
	GameStateManager* manager;

	static const int MENU_COUNT = 4;

	sf::Font font;
	sf::Text titleText;
	sf::Text strickeForceText;
	sf::Text* menuObjects;
	sf::RectangleShape selectionButton;
	sf::RectangleShape titleUnderline;
	sf::Text pressEnter;
	sf::Clock blinkClock;
	bool showEnter;

	int selection;

	sf::Clock inputClock;
	static const float COOLDOWN;

	static const float MENU_X;
	static const float MENU_START_Y;
	static const float OBJECT_SPACING;
	static const float BUTTONW;
	static const float BUTTONH;


	void moveButton() {
		float newY = MENU_START_Y + selection * OBJECT_SPACING;
		selectionButton.setPosition(MENU_X, newY);
	}


	void updateColors() {
		for (int i = 0; i < MENU_COUNT; i++) {

			if (i == selection) menuObjects[i].setFillColor(sf::Color(15, 15, 15));
			else
				menuObjects[i].setFillColor(sf::Color(170, 170, 170));
		}
	}

public:
	Menu(GameStateManager* mgr ) : selection(0), showEnter(true), manager(mgr) {
		menuObjects = new sf::Text[MENU_COUNT];

		font.loadFromFile("Sprites/ARCADE_N.TTF");
		titleText.setFont(font);
		titleText.setString("METAL SLUG");
		titleText.setCharacterSize(68);
		titleText.setFillColor(sf::Color(255, 188, 0));
		titleText.setPosition(148.0, 90.0);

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
		pressEnter.setPosition(282.0, 628.0);

		inputClock.restart();
		blinkClock.restart();


	}

	~Menu(){
		delete[] menuObjects;
	}


	void handleInput(sf::RenderWindow& window, float dt); 

	//

	void update(float dt) {
		if (blinkClock.getElapsedTime().asSeconds() > 0.55) {
			showEnter = !showEnter;
			blinkClock.restart();
		}
	}

	void render(sf::RenderWindow& window) {
		window.draw(titleUnderline);
		window.draw(titleText);
		window.draw(strickeForceText);
		window.draw(selectionButton);

		for (int i = 0; i < MENU_COUNT; i++)
			window.draw(menuObjects[i]);

		if (showEnter) window.draw(pressEnter);
	}

	


};

const float Menu::COOLDOWN = 0.18;
const float Menu::MENU_X = 310.0;
const float Menu::MENU_START_Y = 310.0;
const float Menu::OBJECT_SPACING = 72.0;
const float Menu::BUTTONW = 380.0;
const float Menu::BUTTONH = 58.0;



class Survival : public GameState {
private:
	Texture bgTexture;
	Sprite bgA;
	Sprite bgB;

	float scrollSpeed;
	float stripWidth;
	float stripHeight;
	float stripY;
	

public:
	Survival() {
		bgTexture.loadFromFile("Sprites/level1Biome1.png");

		stripWidth = 740.0;//540.0
		stripHeight = 360.0;
		stripY = 46.0f;

		scrollSpeed = 120.0;

		bgA.setTexture(bgTexture);
		bgB.setTexture(bgTexture);

		bgA.setTextureRect(IntRect(40, stripY, stripWidth, stripHeight));
		bgB.setTextureRect(IntRect(40, stripY, stripWidth, stripHeight));

		float scaleY = 900.0 / stripHeight;
		float scaleX = scaleY;

		bgA.setScale(scaleX, scaleY);
		bgB.setScale(scaleX, scaleY);

		float scaledWidth = stripWidth * scaleX;
		bgA.setPosition(0.0, 0.0);
		bgB.setPosition(scaledWidth, 0.0);

	}

	void handleInput(RenderWindow& window, float dt) {

	}

	void update(float dt) {

		float scaledWidth = bgA.getScale().x * stripWidth;

		bgA.move(-scrollSpeed * dt, 0.0);
		bgB.move(-scrollSpeed * dt, 0.0);

		if (bgA.getPosition().x + scaledWidth <= 0) {
			bgA.setPosition(bgB.getPosition().x + scaledWidth, 0.0);
		}

		if (bgB.getPosition().x + scaledWidth <= 0) {
			bgB.setPosition(bgA.getPosition().x + scaledWidth, 0.0);
		}


	}
	

	void render(RenderWindow& window) {

		window.draw(bgA);
		window.draw(bgB);

	}


};



class Campaign : public GameState {
private:
	Texture bgTexture;
	Sprite bgSprite;


public:
	Campaign() {
		bgTexture.loadFromFile("Sprites/mainMenu.jpg");
		bgSprite.setTexture(bgTexture);
		bgSprite.setScale(
			1000.0f / bgTexture.getSize().x,
			700.0f / bgTexture.getSize().y
		);
	}

	void handleInput(RenderWindow& window, float dt) {

	}

	void update(float dt) {

	}


	void render(RenderWindow& window) {

		window.draw(bgSprite);

	}


};


class SelfPlay : public GameState {
private:
	Texture bgTexture;
	Sprite bgSprite;


public:
	SelfPlay() {
		bgTexture.loadFromFile("Sprites/mainMenu.jpg");
		bgSprite.setTexture(bgTexture);
		bgSprite.setScale(
			1000.0f / bgTexture.getSize().x,
			700.0f / bgTexture.getSize().y
		);
	}

	void handleInput(RenderWindow& window, float dt) {

	}

	void update(float dt) {

	}


	void render(RenderWindow& window) {

		window.draw(bgSprite);

	}


};

class GameStateManager {

private:
	GameState* currentState;




public:
	GameStateManager(): currentState(nullptr) {}

	void setState(GameState* newState) {
		delete currentState;
		currentState = newState;
	}

	void handleInput(sf::RenderWindow& window, float dt) {
		if (currentState) currentState->handleInput(window, dt);
	}

	void update(float dt) {
		if (currentState) currentState->update(dt);
	}

	void render(sf::RenderWindow& window) {
		if (currentState) currentState->render(window);
	}

	~GameStateManager() {
		delete currentState;
	}

};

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
		if (selection == 3)
			window.close();
		if (selection == 0) {
			manager->setState(new Survival());
			return;
		}


		inputClock.restart();
	}



}



class Game {

private:
	GameStateManager stateManager;
	sf::RenderWindow window;
	sf::Clock clock;

public:
	Game() :window(sf::VideoMode(1000, 700), "Metal Slug") {
		window.setFramerateLimit(60);
		stateManager.setState(new Menu(&stateManager));
	}

	void run() {

		while (window.isOpen()) {
			float dt = clock.restart().asSeconds();
			sf::Event event;

			while (window.pollEvent(event)) {
				if (event.type == sf::Event::Closed) window.close();
			}

			stateManager.handleInput(window, dt);
			stateManager.update(dt);

			window.clear(sf::Color(8, 8, 18));

			stateManager.render(window);
			window.display();
		}

	


		return;
	}


};