#include "SelfPlay.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>

namespace {
constexpr int TrialLimit = 30 * 60;
constexpr int StallLimit = 5 * 60;
constexpr int DecisionInterval = 6;

float normalized(float value, float scale)
{
    return std::clamp(value / scale, -1.f, 1.f);
}
}

Entity& PlayState::controlledActor() const
{
    if (!playableCharacter->isActive()) {
        for (int i = 0; i < entityManager->getCount(); ++i) {
            auto* vehicle = dynamic_cast<Vehicle*>(entityManager->getEntity(i));
            if (vehicle && vehicle->getOccupier() == playableCharacter) return *vehicle;
        }
    }
    return *playableCharacter;
}

EntityRect PlayState::actorOnScreen() const
{
    auto body = controlledActor().getBounds();
    body.x -= levelManager->getCamX();
    body.y -= levelManager->getCamY();
    return body;
}

neat::Inputs PlayState::observe() const
{
    neat::Inputs inputs{};
    Entity& actor = controlledActor();
    const auto body = actor.getBounds();
    const int x = body.x + body.width / 2, y = body.y + body.height / 2;
    const Level& level = *levelManager->getCurrentLvl();
    inputs[neat::Health] = normalized(playableCharacter->getHealth(), float(playableCharacter->getMaxHealth()));
    inputs[neat::Grounded] = actor.isOnGround();
    inputs[neat::VerticalSpeed] = normalized(actor.getSpeedY(), MAX_FALL);
    inputs[neat::Facing] = actor.isFacingRight() ? 1.f : -1.f;
    inputs[neat::Position] = normalized(float(x), float(level.width * BLOCK_SIZE));
    auto terrain = [&](int offset) {
        const int col = std::clamp((x + offset) / BLOCK_SIZE, 0, level.width - 1);
        for (int row = 0; row < level.height; ++row) {
            const char tile = level.getBlock(col, row);
            if (tile == BLOCK_SOLID || tile == BLOCK_INDESTRUCTIBLE)
                return normalized(float(row * BLOCK_SIZE - body.y - body.height), 96.f);
        }
        return 1.f;
    };
    inputs[neat::TerrainLeft] = terrain(-body.width / 2 - BLOCK_SIZE);
    inputs[neat::TerrainRight] = terrain(body.width / 2 + BLOCK_SIZE);
    inputs[neat::Mounted] = actor.isVehicle() ? (actor.getType() == 61 ? 1.f : 0.5f) : 0.f;

    float nearestEnemy = std::numeric_limits<float>::max(), nearestShot = nearestEnemy;
    for (int i = 0; i < entityManager->getCount(); ++i) {
        Entity* e = entityManager->getEntity(i);
        if (!e->isActive()) continue;
        if ((e->getType() == 60 || e->getType() == 61) && body.overlaps(e->getBounds()))
            inputs[neat::VehicleNearby] = 1.f;
        if (!e->isEnemy()) continue;
        auto sense = [&](int targetX, int targetY, float& nearest, neat::Sensor present,
                         neat::Sensor dx, neat::Sensor dy) {
            const float deltaX = float(targetX - x), deltaY = float(targetY - y);
            const float squared = deltaX * deltaX + deltaY * deltaY;
            if (squared >= nearest) return;
            nearest = squared;
            inputs[present] = 1.f;
            inputs[dx] = normalized(deltaX, float(SCREEN_W));
            inputs[dy] = normalized(deltaY, float(SCREEN_H / 2));
        };
        sense(e->getX() + e->getW() / 2, e->getY() + e->getH() / 2,
            nearestEnemy, neat::EnemyPresent, neat::EnemyX, neat::EnemyY);
        if (e->getShowBullet())
            sense(e->getBulletX(), e->getBulletY(), nearestShot, neat::ShotPresent, neat::ShotX, neat::ShotY);
    }
    return inputs;
}

void PlayState::drive(const neat::Outputs& actions, bool interact)
{
    const int movement = int(actions[neat::Move] > 0.2f) - int(actions[neat::Move] < -0.2f);
    const bool up = actions[neat::Jump] > 0.25f, shoot = actions[neat::Shoot] > 0.25f;
    if (auto* vehicle = dynamic_cast<Vehicle*>(&controlledActor())) {
        const int vertical = int(actions[neat::Descend] > 0.25f) - int(up);
        vehicle->applyPilotControls(movement, vertical, shoot, interact);
    } else {
        playableCharacter->applyControls(movement, up, shoot, actions[neat::Melee] > 0.25f && !playableCharacter->getMeleeAttack(), interact);
    }
}

struct SelfPlayState::Trial {
    PlayState world{CAMPAIGN, true};
    neat::Network network;
    int ticks = 0, idle = 0, progress = 0, lastScore = 0;
    bool useDown = false, finished = false;
    double fitness = 0;

    explicit Trial(const neat::Genome& genome) : network(genome) {}

    void step(float dt)
    {
        if (finished) return;
        if (ticks % DecisionInterval == 0) {
            const auto actions = network.activate(world.observe());
            const bool use = actions[neat::UseVehicle] > 0.25f;
            world.drive(actions, use && !useDown);
            useDown = use;
        }
        world.update(dt);
        ++ticks;
        Entity& actor = world.controlledActor();
        const int reached = world.stage() * LEVEL_W * BLOCK_SIZE + actor.getX() - SCREEN_W / 2;
        idle = reached > progress || world.score > lastScore ? 0 : idle + 1;
        progress = std::max(progress, reached);
        lastScore = world.score;
        PlayerSoldier* player = world.getPlayerSoldier();
        const double health = double(player->getHealth()) / player->getMaxHealth();
        fitness = progress * 0.25 + world.score + 1000 * world.stage() + 10 * health;
        finished = !actor.isActive() || ticks >= TrialLimit || idle >= StallLimit || world.stage() >= MAX_LEVELS;
    }
};

SelfPlayState::SelfPlayState(GameStateManager& owner, Leaderboard& leaderboard,
    std::filesystem::path record, unsigned seed)
    : manager(owner), board(leaderboard), recordPath(std::move(record)), best(neat::loadChampion(recordPath)),
      population(seed, best ? &best->genome : nullptr), candidate(std::make_unique<Trial>(population.candidate()))
{
    if (soundtrack.openFromFile("Sprites/themeSong1.ogg")) {
        soundtrack.setLoop(true);
        soundtrack.play();
    }
    caption.setFont(Renderer::font);
    caption.setCharacterSize(14);
}

SelfPlayState::~SelfPlayState()
{
    if (candidate && candidate->ticks) recordCandidate();
}

void SelfPlayState::recordCandidate()
{
    if (!best || candidate->fitness > best->fitness) {
        best = neat::Champion{candidate->fitness, population.candidate()};
        savePending = true;
    }
    if (savePending) savePending = !neat::saveChampion(recordPath, *best);
}

void SelfPlayState::startComparison()
{
    comparison.reset();
    if (comparing && best) {
        referenceFitness = best->fitness;
        comparison = std::make_unique<Trial>(best->genome);
        // Match the candidate's elapsed simulation time even when B is pressed mid-run.
        for (int i = 0; i < candidate->ticks && !comparison->finished; ++i)
            comparison->step(1.f / 60.f);
    }
}

void SelfPlayState::toggleComparison()
{
    comparing = !comparing;
    startComparison();
}

void SelfPlayState::handleInput(sf::RenderWindow&, float)
{
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
        manager.setState(new Menu(&manager, board));
        return;
    }
    const bool b = sf::Keyboard::isKeyPressed(sf::Keyboard::B);
    const bool tab = sf::Keyboard::isKeyPressed(sf::Keyboard::Tab);
    if (b && !bDown) toggleComparison();
    if (tab && !tabDown) fast = !fast;
    bDown = b;
    tabDown = tab;
}

void SelfPlayState::update(float dt)
{
    for (int step = 0; step < (fast ? 8 : 1); ++step) {
        if (candidate->finished) {
            population.finish(candidate->fitness);
            candidate = std::make_unique<Trial>(population.candidate());
            startComparison();
        }
        candidate->step(dt);
        if (comparison) comparison->step(dt);
        if (candidate->finished) {
            recordCandidate();
            break;
        }
    }
}

void SelfPlayState::label(sf::RenderWindow& window, const std::string& text, float y, const sf::Color& color)
{
    caption.setString(text);
    caption.setFillColor(color);
    caption.setPosition(14.f, y);
    window.draw(caption);
}

void SelfPlayState::drawLane(sf::RenderWindow& window, Trial& trial, float top, float height)
{
    const auto original = window.getView();
    const auto viewport = original.getViewport();
    const auto body = trial.world.actorOnScreen();
    const float center = std::clamp(body.y + body.height / 2.f, height / 2, SCREEN_H - height / 2);
    sf::View lane({SCREEN_W / 2.f, center}, {float(SCREEN_W), height});
    lane.setViewport({viewport.left, viewport.top + viewport.height * top / SCREEN_H,
        viewport.width, viewport.height * height / SCREEN_H});
    window.setView(lane);
    trial.world.render(window);
    sf::CircleShape marker(7.f, 3);
    marker.setOrigin(7.f, 7.f);
    marker.setRotation(180.f);
    marker.setPosition(body.x + body.width / 2.f, std::max(center - height / 2.f + 9.f, body.y - 11.f));
    marker.setFillColor(&trial == comparison.get() ? sf::Color(255, 200, 73) : sf::Color(123, 230, 255));
    marker.setOutlineColor(sf::Color(20, 22, 28));
    marker.setOutlineThickness(1.f);
    window.draw(marker);
    window.setView(original);
}

void SelfPlayState::render(sf::RenderWindow& window)
{
    const sf::Color gold(255, 200, 73);
    const float split = comparison ? SCREEN_H / 2.f : float(SCREEN_H);
    drawLane(window, *candidate, 66.f, split - 66.f);
    std::ostringstream status;
    status << "GEN " << population.generation() << "   PLAYER " << population.candidateNumber()
        << "/" << neat::Population::Size << "   SPECIES " << population.speciesCount()
        << "   FITNESS " << int(candidate->fitness) << "   BEST ";
    if (best) status << int(best->fitness); else status << "--";
    label(window, status.str(), 8.f, sf::Color::White);
    std::string controls = comparing && !best ? "B: WAITING FOR FIRST RUN" : "B: COMPARE BEST";
    if (comparison) controls = "B: HIDE BEST";
    controls += fast ? "   TAB: SPEED 8X" : "   TAB: SPEED 1X";
    controls += "   ESC: MENU";
    if (savePending) controls += "   SAVE PENDING";
    label(window, controls, 36.f, gold);
    if (comparison) {
        drawLane(window, *comparison, split + 38.f, SCREEN_H - split - 38.f);
        label(window, "ALL-TIME BEST   RECORD " + std::to_string(int(referenceFitness))
            + "   LIVE FITNESS " + std::to_string(int(comparison->fitness)), split + 10.f, gold);
    }
}
