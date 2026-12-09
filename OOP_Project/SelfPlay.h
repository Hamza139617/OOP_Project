#pragma once
#include "Game.h"
#include "Neat.h"
#include <memory>

class SelfPlayState final : public GameState {
public:
    SelfPlayState(GameStateManager& manager, Leaderboard& board,
        std::filesystem::path record = neat::championPath(), unsigned seed = std::random_device{}());
    ~SelfPlayState() override;
    void handleInput(sf::RenderWindow&, float) override;
    void update(float dt) override;
    void render(sf::RenderWindow& window) override;
    void toggleComparison();

private:
    struct Trial;
    void recordCandidate();
    void startComparison();
    void drawLane(sf::RenderWindow& window, Trial& trial, float top, float height);
    void label(sf::RenderWindow& window, const std::string& text, float y, const sf::Color& color);

    GameStateManager& manager;
    Leaderboard& board;
    std::filesystem::path recordPath;
    std::optional<neat::Champion> best;
    neat::Population population;
    std::unique_ptr<Trial> candidate, comparison;
    sf::Music soundtrack;
    sf::Text caption;
    bool comparing = false, fast = false, savePending = false;
    bool bDown = false, tabDown = false;
    double referenceFitness = 0;
};
