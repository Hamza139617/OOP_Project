#pragma once

class PlayState {

private:



public:


};

class GameState {

private:
	PlayState* play;


public:


};

class GameStateManager {

private:
	GameState* state;



public:



};



class Game {

private:
	GameStateManager stateManager;

public:
	void run() {

		return;
	}


};