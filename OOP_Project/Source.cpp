#include <SFML/Graphics.hpp>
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
    sf::RenderWindow window(sf::VideoMode(1000, 700), "Professional SFML Demo");
    window.setFramerateLimit(60);

    Player player;

    sf::Clock clock; // for delta time

    // ---------------- GAME LOOP ----------------
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // -------- EVENTS --------
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        // -------- UPDATE --------
        player.handleInput(dt);
        player.keepInsideWindow(window);

        // -------- RENDER --------
        window.clear(sf::Color(30, 30, 30)); // dark background
        player.draw(window);
        window.display();
    }

    return 0;
}