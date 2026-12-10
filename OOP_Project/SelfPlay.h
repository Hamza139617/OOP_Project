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
    friend struct DuelIntegrationChecks;
    struct Trial;
    void recordCandidate();
    void saveSession();
    void loadSession();
    void resetSession();
    struct Epoch {double player,enemy;int clears,losses,victories;};
    std::vector<Epoch> history;
    int clears=0, losses=0, victories=0;
    bool stats=false, statsDown=false, resetDown=false;
    void startComparison();
    void drawLane(sf::RenderWindow& window, Trial& trial, float top, float height);
    void label(sf::RenderWindow& window, const std::string& text, float y, const sf::Color& color);

    GameStateManager& manager;
    Leaderboard& board;
    std::filesystem::path recordPath;
    std::optional<neat::Champion> best;
    neat::Genome playerSeed,enemySeed;
    neat::Population population,opponents;
    std::optional<neat::Champion> enemyBest;
    std::filesystem::path enemyPath,sessionPath;
    double firstEnemyFitness=0;
    std::unique_ptr<Trial> candidate, comparison;
    sf::Music soundtrack;
    sf::Text caption;
    bool comparing = false, fast = false, savePending = false;
    bool bDown = false, tabDown = false;
    double referenceFitness = 0, firstCourseFitness = 0;
    int course = 0;
};
