#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

class EntityManager;
class LevelManager;

class GameStateManager;


class GameState {

protected:
  sf::Texture bgTexture;
	sf::Sprite bgA;
	sf::Sprite bgB;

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
    sf::Music music;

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


  void handleInput(sf::RenderWindow& window, float dt) override;

	//

  void update(float dt) override;

  void render(sf::RenderWindow& window) override;

	


};



class PlayState : public GameState { // Inherits from game state 
	// it will represent the mode 

private:
	EntityManager* entityManager;
	LevelManager* levelManager;
    sf::Music music;
	int mode;

public:
	PlayState(int m);

   void handleInput(sf::RenderWindow& window, float dt) override;

  void update(float dt) override;


  void render(sf::RenderWindow& window) override;


};


class GameStateManager {
	 // manages the game state 


private:
	GameState* currentState;




public:
	GameStateManager(): currentState(nullptr) {}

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