// Run from the asset directory and link against the same objects as MissionRegression.
#include "SelfPlay.h"
#include "Renderer.h"
#include "CombatPolicy.h"
#include <cmath>
#include <iostream>

int main()
{
    sf::RenderWindow window(sf::VideoMode(SCREEN_W, SCREEN_H), "Combat pilot regression", sf::Style::None);
    window.setVisible(false);
    if (!Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF"))
        return 1;
    auto founder = combat::founder(false);
    neat::Population population(19, &founder);
    bool passed = true;
    for (int mode : {SURVIVAL, CAMPAIGN})
    {
        PlayState world(mode, true, nullptr, nullptr, NORMAL, mode == SURVIVAL ? 42u : 173u);
        world.useOpponent(combat::founder(true));
        neat::Network pilot(population.candidate());
        neat::Outputs actions{};
        neat::Inputs senses{};
        int kills = 0, idle = 0;
        bool useDown = false;
        for (int tick = 0; tick < 30 * 60 * 60 && !world.simulationEnded(); ++tick)
        {
            if (tick % 6 == 0)
            {
                senses = world.observe();
                actions = pilot.activate(senses);
            }
            bool use = actions[neat::UseVehicle] > .25f;
            world.drive(actions, use && !useDown);
            useDown = use;
            const int stageBefore=world.stage(), scoreBefore=world.score;
            world.update(1.f / 60.f);
            idle = world.enemyKills()!=kills || world.stage()!=stageBefore || world.score>scoreBefore ? 0 : idle+1;
            kills = world.enemyKills();
            if (idle >= 60 * 60 || tick % 1800 == 0)
            {
                auto &actor = world.controlledActor();
                std::cout << "mode " << mode << " tick " << tick << " kills " << kills << " "
                          << world.objective() << " actor " << actor.getType() << " pos " << actor.getX() << ","
                          << actor.getY() << " target " << senses[neat::EnemyX] * SCREEN_W << ","
                          << senses[neat::EnemyY] * SCREEN_H / 2 << " bearing " << senses[neat::TargetBearing]
                          << " wall " << senses[neat::Obstructed] << " objective " << senses[neat::ObjectiveX]
                          << " blast " << senses[neat::BlastTarget] << " grenades "
                          << world.getPlayerSoldier()->grenades << " lives " << world.livesRemaining()
                          << std::endl;
            }
            if (idle >= 60 * 60)
                break;
        }
        std::cout << "mode " << mode << " level index " << world.stage() << " kills " << world.enemyKills()
                  << " quota " << world.campaignProgress() << std::endl;
        passed &= world.simulationEnded() && world.stage()==MAX_LEVELS && world.enemyKills()>0;
    }
    return passed ? 0 : 1;
}
