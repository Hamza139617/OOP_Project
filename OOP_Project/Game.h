#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include "LevelManager.h"
using namespace sf;

class EntityManager;
class LevelManager;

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
    inline static constexpr float COOLDOWN = 0.18f;

	inline static constexpr float MENU_X = 310.0f;
	inline static constexpr float MENU_START_Y = 310.0f;
	inline static constexpr float OBJECT_SPACING = 72.0f;
	inline static constexpr float BUTTONW = 380.0f;
	inline static constexpr float BUTTONH = 58.0f;


	void moveButton();


	void updateColors();

public:
	Menu(GameStateManager* mgr);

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
    Music music;
	int mode;

public:
	PlayState(int m);

   void handleInput(RenderWindow& window, float dt) override;

  void update(float dt) override;


  void render(RenderWindow& window) override;


};


class GameStateManager {
	 // manages the game state 


private:
	GameState* currentState;




public:
	GameStateManager();

	void setState(GameState* newState);

	void handleInput(RenderWindow& window, float dt);

	void update(float dt);

	void render(RenderWindow& window);

	~GameStateManager();

};



class Game {  // this representsthe wole gme 

private:
	GameStateManager stateManager;
	RenderWindow window;
	Clock clock;

public:
	Game();

	void run();


};