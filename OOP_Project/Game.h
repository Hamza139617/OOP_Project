#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Entity.h"
#include <array>
#include "MissionTimeline.h"
#include "MissionAudio.h"
#include "PlayerStyle.h"
#include <memory>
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
	virtual void handleEvent(const sf::Event&) {}
	virtual void handleInput(sf::RenderWindow& window, float dt) = 0;
	virtual void update(float dt) = 0;
	virtual void render(sf::RenderWindow& window) = 0;



	virtual ~GameState() {}





};

class Menu : public GameState {

private:
	GameStateManager* manager;
    Music music;
    VoiceStart voice;
    bool retryWasDown=false;
    float voiceNotice=-1, menuTime=0;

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
	int campaignProfile = NORMAL;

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


class PlayState : public GameState {
    friend class MissionArchive;
    friend struct MissionScenarios;
	// it will represent the mode 

private:
	EntityManager* entityManager;
	LevelManager* levelManager;
	PlayerSoldier* playableCharacter;
    MissionMusic music;
    std::unique_ptr<MissionSounds> sounds;
    float footTravel=0;


	SpawnManager spawner;
	int currentLvlIdx;
	
	GameRunTime runtime;
	UrduTerminal terminal;
	sf::Clock msClock;


	int mode;

	int currentLevel;
	bool levelLoaded;
	bool training;

	int lastBiome;
    sf::Sprite previousA, previousB;
    float biomeFade=0;
    void refreshBackdrop();
	std::array<std::unique_ptr<PlayerSoldier>, 4> reserves;
    GameStateManager* owner;
    Leaderboard* leaderboard;
    MissionTimeline timeline;
    PlayerStyle style, importedStyle;
    EncounterMemory encounters;
    StyleInput lastInput;
    int searchDirection=1;
    int fusionMask=15;
    float checkpointAge=0;
    bool fusionUsed=false,help=false;
    float fusionCooldown=0, autoTime=0, decisionTime=0, noticeTime=0;
    StyleInput autoInput;
    std::string notice;
    void summon(bool ghost);
    void updateAllies(float dt);
    void message(std::string text) { notice=std::move(text); noticeTime=2.5f; }
    bool rewindWasDown=false, branchWasDown=false, grenadeRequested=false, fireRequested=false;
    float transitionTime=0;
    int clearedStage=0;
    bool finishedCard=false;
    bool ended = false;
    bool developer = false;
    std::array<bool, sf::Keyboard::KeyCount> keys{};
    bool tookDamage = false;
    void bindStats();
    bool switchSoldier();
    void endRun(bool won);
    bool changeWasDown = false;
	bool changeRequested = false;

	
	sf::Text scoreTxt;



public:

	int score = 0;
	PlayState(int m, bool training = false, GameStateManager* owner = nullptr, Leaderboard* board = nullptr, int profile = NORMAL, unsigned courseSeed = 0);
	Entity& controlledActor() const;
	EntityRect actorOnScreen() const;
	neat::Inputs observe() const;
	void drive(const neat::Outputs& actions, bool interact);
    int livesRemaining() const;
    int campaignProgress() const;
    int enemyKills() const;
    const BattleStats& battle()const {return entityManager->battle;}
    void useOpponent(const neat::Genome& g){entityManager->useOpponent(g);}
    std::string objective() const {return spawner.objective(spawner.patrolDirection(controlledActor().getX(),levelManager->getCamX()));}
    bool simulationEnded() const {return ended;}
    neat::Outputs lastActions{};
	int levelMode() const {return mode;}
    int stage() const { return currentLevel; }

   void handleInput(RenderWindow& window, float dt) override;
   void handleEvent(const sf::Event& event) override;
   PlayerSoldier* getPlayerSoldier();

  void update(float dt) override;


  void render(RenderWindow& window) override;
  ~PlayState() override;

};


class GameStateManager {
	 // manages the game state 


private:
	GameState* currentState;
	GameState* pendingState = nullptr;




public:
	GameStateManager();
	void applyPending();
	void handleEvent(const sf::Event& event) { if (currentState) currentState->handleEvent(event); }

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
	void handleEvent(const sf::Event& event) override { board.handleEvent(event); }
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
