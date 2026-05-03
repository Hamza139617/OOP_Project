#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "LevelManager.h"
using namespace sf;

class GameStateManager;


class GameState {

protected:
	Texture bgTexture;
	Sprite bgA;
	Sprite bgB;

	float scrollSpeed;
	float stripWidth;
	float stripHeight;
	float stripY;



public:
	virtual void handleInput(sf::RenderWindow& window, float dt) = 0;
	virtual void update(float dt) = 0;
	virtual void render(sf::RenderWindow& window) = 0;



	virtual ~GameState() {}





};

class Menu : public GameState {

private:
	GameStateManager* manager;
	Music music;

	static const int MENU_COUNT = 5;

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


	void moveButton();


	void updateColors();

public:
	Menu(GameStateManager* mgr);

	~Menu();


	void handleInput(sf::RenderWindow& window, float dt); 

	//

	void update(float dt);

	void render(sf::RenderWindow& window);

	


};





class PlayState : public GameState { // Inherits from game state 
	// it will represent the mode 

private:
	EntityManager* entityManager;
	LevelManager* levelManager;
	Music music;
	int mode;

public:
	PlayState(int m);

	void handleInput(RenderWindow& window, float dt);

	void update(float dt);


	void render(RenderWindow& window);


};


class GameStateManager {
	 // manages the game state 


private:
	GameState* currentState;




public:
	GameStateManager();

	void setState(GameState* newState);

	void handleInput(sf::RenderWindow& window, float dt);

	void update(float dt);

	void render(sf::RenderWindow& window);

	~GameStateManager();

};



class Game {  // this representsthe wole gme 

private:
	GameStateManager stateManager;
	sf::RenderWindow window;
	sf::Clock clock;

public:
	Game();

	void run();


};