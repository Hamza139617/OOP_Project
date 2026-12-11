#include <algorithm>
#include "CombatPolicy.h"
#include "Game.h"
#include "Renderer.h"
#include "SelfPlay.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace
{
void check(bool ok, const char *why)
{
    if (!ok)
        throw std::runtime_error(why);
}
std::string snapshot(const neat::Population &p)
{
    std::ostringstream out;
    p.write(out);
    return out.str();
}
} // namespace

struct DuelIntegrationChecks
{
    static void run(GameStateManager &manager, Leaderboard &board, const std::filesystem::path &record,
                    sf::RenderWindow &window)
    {
        int generation, member;
        std::string playerState, enemyState;
        {
            SelfPlayState duel(manager, board, record, 19);
            for (int epoch = 1; epoch <= 2; ++epoch)
            {
                std::array<int,2> wins{};
                for (int tick = 0;
                     duel.population.generation() == epoch && tick < 2 * neat::Population::Size * (30 * 60 * 60 + 2); ++tick)
                {
                    const int course=duel.course, previousWins=duel.victories;
                    duel.update(1.f / 60.f);
                    if (duel.course!=course) {
                        const int total=duel.population.generation()==epoch ? duel.victories : duel.history.back().victories;
                        wins[course]+=total-previousWins;
                    }
                }
                std::cout<<"Victories by mode: Survival "<<wins[0]<<", Campaign "<<wins[1]<<std::endl;
                check(duel.population.generation() == epoch + 1 && duel.opponents.generation() == epoch + 1,
                      "full two-course generation rollover");
                const auto &result = duel.history.back();
                std::cout << "Full production generation " << epoch << ": " << result.clears
                          << " of 48 rounds cleared at least one stage, " << result.losses << " squad defeats, "
                          << result.victories << " full victories, mean fitness " << result.player << "/"
                          << result.enemy << std::endl;
            }
            check(duel.history.size() == 2 && duel.history.front().clears > 0,
                  "history missing actual level clear");
            check(neat::loadChampion(record).has_value() && neat::loadChampion(duel.enemyPath).has_value(),
                  "champion missing");
            duel.toggleComparison();
            duel.update(1.f / 60.f);
            duel.stats = true;
            window.clear();
            duel.render(window);
            sf::Texture pixels;
            check(pixels.create(SCREEN_W, SCREEN_H), "statistics texture");
            pixels.update(window);
            check(pixels.copyToImage().saveToFile((record.parent_path() / "duel-statistics.png").string()),
                  "statistics capture");
            generation = duel.population.generation();
            member = duel.population.candidateNumber();
            playerState = snapshot(duel.population);
            enemyState = snapshot(duel.opponents);
        }
        SelfPlayState resumed(manager, board, record, 20);
        check(generation == resumed.population.generation() && member == resumed.population.candidateNumber() &&
                  snapshot(resumed.population) == playerState && snapshot(resumed.opponents) == enemyState &&
                  resumed.history.size() == 2,
              "full session did not resume");
        resumed.resetSession();
        check(resumed.population.generation() == 1 && resumed.opponents.generation() == 1 &&
                  resumed.history.empty() && !resumed.best && !resumed.enemyBest,
              "training reset failed");
    }
};

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try
    {
        sf::RenderWindow window(sf::VideoMode(SCREEN_W, SCREEN_H), "Evolution verification", sf::Style::None);
        window.setVisible(false);
        check(Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF"), "assets");
        auto pf = combat::founder(false), ef = combat::founder(true);
        for (const auto *g : {&pf, &ef})
        {
            check(g->genes[0].weight == .61f && g->genes[1].weight == .78f, "workbook prior and weight");
            neat::Population initial(19, g);
            for (int i = 0; i < neat::Population::Size; ++i)
            {
                const auto &member = initial.candidate();
                for (const auto &prior : g->genes)
                    check(std::any_of(member.genes.begin(), member.genes.end(),
                                      [&](const auto &edge)
                                      {
                                          return edge.from == prior.from && edge.to == prior.to &&
                                                 edge.weight == prior.weight;
                                      }),
                          "initial population changed a supplied coefficient");
                initial.finish(0);
            }
            neat::Network n(*g);
            neat::Inputs in{};
            in[neat::EnemyPresent] = 1;
            in[neat::TargetSide] = 1;
            auto a = n.activate(in);
            in[neat::TargetSide] = -1;
            auto b = n.activate(in);
            check(a[neat::Shoot] > .25f && a[neat::Turn] > 0 && b[neat::Turn] < 0,
                  "role responds to visible opponent");
        }
        neat::Population player(19, &pf), hostile(81, &ef);
        for (int generation = 1; generation <= 3; ++generation)
        {
            int kills = 0;
            double damage = 0;
            for (int index = 0; index < neat::Population::Size; ++index)
            {
                PlayState world(SURVIVAL, true);
                world.useOpponent(hostile.candidate());
                neat::Network n(player.candidate());
                neat::Outputs actions{};
                bool used = false;
                // Include the opening grace period and several full patrols before evaluating combat.
                for (int i = 0; i < 90 * 60 && !world.simulationEnded(); ++i)
                {
                    if (i % 6 == 0)
                        actions = n.activate(world.observe());
                    bool use = actions[neat::UseVehicle] > .25f;
                    world.drive(actions, use && !used);
                    used = use;
                    world.update(1.f / 60.f);
                }
                kills += world.enemyKills();
                auto battle = world.battle();
                damage += battle.damageTaken;
                player.finish(world.enemyKills() * 100. + battle.damageDealt);
                hostile.finish(battle.damageTaken + (8 - world.livesRemaining()) * 150.);
                if (index == 7)
                {
                    for (auto *pop : {&player, &hostile})
                    {
                        std::string saved = snapshot(*pop);
                        std::istringstream input(saved);
                        neat::Population clone(1);
                        check(clone.read(input) && snapshot(clone) == saved, "population resume changed state");
                        auto control = *pop;
                        for (int k = 0; k < neat::Population::Size; ++k)
                        {
                            clone.finish(k * 2);
                            control.finish(k * 2);
                        }
                        check(snapshot(clone) == snapshot(control), "resumed evolution diverged");
                    }
                }
            }
            check(kills > 0 && damage > 0, "both sides must engage");
            std::cout << "Generation " << generation << " kills " << kills << " damage to squad " << damage
                      << " species " << player.speciesCount() << "/" << hostile.speciesCount() << std::endl;
        }
        check(player.generation() == 4 && hostile.generation() == 4, "both populations evolved");
        const auto record = std::filesystem::path(argv[1]) / "duel-best.txt";
        GameStateManager manager;
        Leaderboard board("leaderboard.csv");
        DuelIntegrationChecks::run(manager, board, record, window);
        std::cout << "PASS role seeding, three combat generations, deterministic population continuation, "
                     "champion comparison and restart\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
