#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "LevelManager.h"
#include"Vehicle.h"
#include "Soldier.h"
#include "Neat.h"
#include"UrduTerminal.h"
#include"LeaderBoard.h"
#include "SpawnManager.h"
using namespace sf;

class EntityManager;
class LevelManager;

class GameStateManager;
class SpawnManager;


class GameState {

protected:
	Sprite bgA;
	Sprite bgB;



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
	static const float COOLDOWN;
	static const float MENU_X;
	static const float MENU_START_Y;
	static const float OBJECT_SPACING;
	static const float BUTTONW;
	static const float BUTTONH;

	Font font;
	Text titleText;
	Text strickeForceText;
	Text* menuObjects;
	RectangleShape selectionButton;
	RectangleShape titleUnderline;
	Text pressEnter;
	Clock blinkClock;
	bool showEnter;


	int selection;

	Clock inputClock;
   
	Leaderboard& board;

	void moveButton();


	void updateColors();

public:
	Menu(GameStateManager* mgr,Leaderboard&board);

	~Menu();


  void handleInput(RenderWindow& window, float dt) override;

	//

  void update(float dt) override;

  void render(RenderWindow& window) override;

	


};


class PlayState : public GameState { // Inherits from game state 
	// it will represent the mode 

private:
	EntityManager* entityManager;
	LevelManager* levelManager;
	PlayerSoldier* playableCharacter;
    Music music;

	sf::Texture heartTexture;
	sf::Sprite heartSprite;

	SpawnManager spawner;
	int currentLvlIdx;
	
	GameRunTime runtime;
	UrduTerminal terminal;
	long elapsedMs;
	sf::Clock msClock;

	sf::Font termFont;

	int mode;

	int currentLevel;
	bool levelLoaded;
	bool training;

	sf::Texture biomeTextures[3];
	int lastBiome;
	bool changeWasDown = false;
	bool changeRequested = false;

	
	sf::Text scoreTxt;



public:

	int score = 0;
	PlayState(int m, bool training = false);
	Entity& controlledActor() const;
	EntityRect actorOnScreen() const;
	neat::Inputs observe() const;
	void drive(const neat::Outputs& actions, bool interact);
	int stage() const { return currentLevel; }

   void handleInput(RenderWindow& window, float dt) override;
   PlayerSoldier* getPlayerSoldier();

  void update(float dt) override;


  void render(RenderWindow& window) override;
  ~PlayState() { delete entityManager; delete levelManager; }

};


class GameStateManager {
	 // manages the game state 


private:
	GameState* currentState;
	GameState* pendingState = nullptr;




public:
	GameStateManager();
	void applyPending();

	void setState(GameState* newState);

	void handleInput(RenderWindow& window, float dt);

	void update(float dt);

	void render(RenderWindow& window);

	~GameStateManager();

};


class LeaderboardState :public GameState
{
	Leaderboard& board;
	GameStateManager* manager;
	Font font;
public:
	LeaderboardState(Leaderboard& board, GameStateManager* mngr) :board(board), manager(mngr) {}
	void handleInput(sf::RenderWindow& window, float t)
	{
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape))
		{
			manager->setState(new Menu(manager, board));
			return;
		}
		if (board.isNameEntryActive()) {}

	}
	void update(float t)
	{
		board.update(t);
	}
	void render(sf::RenderWindow& window)
	{
		if (board.isNameEntryActive())
			board.renderNameEntry(window);
		else
			board.render(window);
	}
	~LeaderboardState() {}
};



class Game {  // this representsthe wole gme 

private:
	GameStateManager stateManager;
	RenderWindow window;
	Clock clock;
	GameRunTime runtime;
	UrduTerminal terminal;
	Clock masterClock;
	Leaderboard board;
	ScoreEntryBuild* build;
public:
	Game();

	void run();

	~Game()
	{
		delete build;
	}
};