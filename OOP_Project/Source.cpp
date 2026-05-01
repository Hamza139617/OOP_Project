#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include "Game.h"
using namespace std;

// ---------------- PLAYER CLASS ----------------
class Player {
private:
    sf::RectangleShape body;
    float speed;

public:
    Player() {
        body.setSize(sf::Vector2f(60.f, 60.f));
        body.setFillColor(sf::Color::Cyan);
        body.setPosition(200.f, 200.f);
        speed = 300.f; // pixels per second
    }

    void handleInput(float dt) {
        sf::Vector2f movement(0.f, 0.f);

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
            movement.y -= speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
            movement.y += speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
            movement.x -= speed * dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
            movement.x += speed * dt;

        body.move(movement);
    }

    void keepInsideWindow(const sf::RenderWindow& window) {
        sf::Vector2f pos = body.getPosition();
        sf::Vector2f size = body.getSize();

        if (pos.x < 0) pos.x = 0;
        if (pos.y < 0) pos.y = 0;
        if (pos.x + size.x > window.getSize().x)
            pos.x = window.getSize().x - size.x;
        if (pos.y + size.y > window.getSize().y)
            pos.y = window.getSize().y - size.y;

        body.setPosition(pos);
    }

    void draw(sf::RenderWindow& window) {
        window.draw(body);
    }
};

// ---------------- MAIN GAME ----------------
int main() {

    

    Game game;
    game.run();



    return 0;
}