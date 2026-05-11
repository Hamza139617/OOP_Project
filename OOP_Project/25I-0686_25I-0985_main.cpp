#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
using namespace std;
// Avoid importing the entire SFML namespace because it can clash with common type names (e.g., Rect).
// Prefer explicit sf:: prefixes.
#include "Entity.h"
#include "Enemy.h"
#include "LevelManager.h"
#include "Soldier.h"
#include "Game.h"


// ---------------- MAIN GAME ----------------
int main() {

    

    Game game;
    game.run();



    return 0;
}