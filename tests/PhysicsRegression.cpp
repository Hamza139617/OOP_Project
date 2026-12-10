#include "Game.h"
#include "Renderer.h"
#include "Enemy.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

constexpr float Tick = 1.f / 60.f;

void check(bool result, const char* label)
{
    if (!result) {
        std::cerr << "FAIL " << label << '\n';
        std::exit(1);
    }
    std::cout << "PASS " << label << '\n';
}

class Probe : public Entity {
public:
    void update(float dt) override {
        applyGravity(dt);
        velocityY = std::min(velocityY, MAX_FALL);
        moveWithTerrain(dt, true);
    }
    void render(int, int) override {}
    void sweep(float dt, bool step = false) { moveWithTerrain(dt, step); }
    bool shot(float& sx, float sy, float speed, float dt) {
        return advanceShot(sx, sy, speed, dt, SCREEN_W);
    }
};

void tick(Entity& actor, int count) {
    while (count--) actor.update(Tick);
}

int main(int argc, char** argv) {
    Level level{};
    level.allocate(40, 30);
    for (int c = 0; c < 40; ++c) level.setBlock(c, 25, BLOCK_INDESTRUCTIBLE);
    for (int c = 8; c < 12; ++c) level.setBlock(c, 15, BLOCK_SOLID);
    for (int r = 15; r < 25; ++r) level.setBlock(20, r, BLOCK_SOLID);
    level.setBlock(6, 24, BLOCK_SOLID);
    for (int c = 1; c < 4; ++c) level.setBlock(c, 18, BLOCK_WATER);

    Probe body;
    body.setSize(32, 48);
    body.setCollisionLevel(&level);
    body.setPos(16, 40);
    tick(body, 240);
    check(body.getY() + body.getH() == 400 && body.isOnGround() && body.getSpeedY() == 0,
        "gravity reaches exact floor even through water");
    tick(body, 240);
    check(body.getY() == 352, "four seconds standing without sinking");

    body.setPos(146, 62);
    body.setVel(0, 5000);
    body.sweep(0.1f);
    check(body.getY() == 192 && body.isOnGround(), "high-speed landing on thin suspended platform");

    body.setPos(191, 192);
    body.setVel(0, 0);
    tick(body, 20);
    check(body.getY() == 192 && body.isOnGround(), "platform holds at one pixel of overlap");
    body.setVel(60, 0);
    tick(body, 1);
    check(body.getX() == 192 && !body.isOnGround(), "leaving platform edge clears ground immediately");
    body.setVel(0, body.getSpeedY());
    tick(body, 40);
    check(body.getY() == 352 && body.isOnGround(), "ledge fall reaches lower floor");

    body.setPos(146, 320);
    body.setVel(0, -2000);
    body.sweep(0.1f);
    check(body.getY() == 256 && body.getSpeedY() == 0 && !body.isOnGround(), "platform underside blocks jump");

    body.setPos(225, 315);
    body.setVel(4000, 0);
    body.sweep(0.1f);
    check(body.getX() == 288 && body.getSpeedX() == 0, "fast right wall impact");
    body.setPos(465, 315);
    body.setVel(-4000, 0);
    body.sweep(0.1f);
    check(body.getX() == 336 && body.getSpeedX() == 0, "fast left wall impact");
    body.setPos(55, 352);
    body.setVel(180, 0);
    tick(body, 8);
    check(body.getY() == 336 && body.isOnGround(), "grounded step climbs one terrain tile");
    body.setPos(100, 352);
    body.placeOnTerrain(level, 85);
    check(body.getY() == 336, "spawn clears full collider footprint");

    float shotX = 290;
    check(!body.shot(shotX, 290, 1200, 0.1f), "projectile sweep hits thin wall");

    auto simulate = [&](int fps) {
        Probe actor;
        actor.setCollisionLevel(&level);
        actor.setPos(18, 100);
        actor.setVel(12.5f, 0);
        double accumulator = 0;
        constexpr double step = 1.0 / 60.0;
        for (int frame = 0; frame < 3 * fps; ++frame) {
            accumulator += 1.0 / fps;
            while (accumulator >= step) {
                actor.update(static_cast<float>(step));
                accumulator -= step;
            }
        }
        return actor.getBounds();
    };
    const auto base = simulate(30);
    check(base.x > 45 && base.y == 384, "fractional motion accumulates at subpixel speed");
    for (int fps : {60, 120, 144, 240}) {
        const auto result = simulate(fps);
        check(result.x == base.x && result.y == base.y, "equal movement at different render cadences");
    }

    if (argc == 2) {
        sf::RenderWindow window(sf::VideoMode(SCREEN_W, SCREEN_H), "OOP gameplay verification", sf::Style::None);
        window.setVisible(false);
        check(Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF"), "renderer loads terrain and font");
        const std::string dest = argv[1];
        auto capture = [&](const std::string& name) {
            sf::Texture screenshot;
            screenshot.create(SCREEN_W, SCREEN_H);
            screenshot.update(window);
            check(screenshot.copyToImage().saveToFile(dest + "/oop-" + name + ".png"), name.c_str());
            window.display();
        };
        Marco marco;
        Tarma tarma;
        Eri eri;
        Fiolina fio;
        PlayerSoldier* roster[] = {&marco, &tarma, &eri, &fio};
        for (int i = 0; i < 4; ++i) {
            auto& player = *roster[i];
            player.setCollisionLevel(&level);
            player.setPos(420 + i * 48, 40);
            tick(player, 120);
            const int groundY = player.getY();
            check(groundY + player.getH() == 400 && player.isOnGround(), "roster character lands exactly");
            player.setVel(0, JUMP_FORCE);
            tick(player, 4);
            check(player.getY() < groundY && !player.isOnGround(), "roster character jumps");
            tick(player, 110);
            check(player.getY() == groundY && player.isOnGround(), "roster character returns to floor");
        }

        for (int i = 0; i < 24; ++i) {
            for (auto* soldier : roster) {
                soldier->setVel(180, soldier->getSpeedY());
                soldier->update(Tick);
            }
        }
        check(std::all_of(std::begin(roster), std::end(roster), [](PlayerSoldier* p) {
            return p->isOnGround() && p->getY() + p->getH() == 400;
        }), "all four roster bodies run together at exact floor height");
        window.clear(sf::Color(39, 48, 59));
        for (auto* soldier : roster) soldier->render(0, 0);
        capture("roster-running");

        Zombie zombie;
        zombie.placeOnTerrain(level, 440);
        zombie.moveTowardPlayer(520);
        tick(zombie, 30);
        check(zombie.getX() > 440 && zombie.getSpeedY() == 0 && zombie.isOnGround(),
            "enemy AI shares entity velocity and terrain support");
        LevelManager stage;
        stage.init(CAMPAIGN, 42);
        check(stage.loadLvl(MAX_LEVELS - 1), "final level loads");
        EntityManager encounter;
        SpawnManager spawns;
        spawns.init(&encounter, stage.getCurrentLvl());
        spawns.populate(MAX_LEVELS - 1);
        check(encounter.getCount() == 1 && encounter.getEntity(0)->isEnemy(), "final level spawns boss");

        GameRunTime runtime;
        int oldHealth = 15;
        int newHealth = 30;
        check(runtime.regField("HEALTH", &oldHealth) && runtime.regField("HEALTH", &newHealth)
            && runtime.modifyField("HEALTH", 5) && oldHealth == 15 && newHealth == 35,
            "character switch updates terminal health binding");

        MetalSlug tank;
        tank.setCollisionLevel(&level);
        tank.setPos(7, 0);
        tick(tank, 180);
        check(tank.isGrounded() && tank.getSpeedY() == 0, "ground vehicle lands on terrain");
        slugFlyer flyer;
        flyer.setCollisionLevel(&level);
        flyer.setPos(200, 0);
        tick(flyer, 180);
        check(flyer.isOnGround(), "unoccupied flyer lands on terrain");
        check(flyer.tryEnter(marco) && !marco.isActive(), "vehicle entry retains pilot");
        flyer.setVel(0, -180);
        tick(flyer, 15);
        check(!flyer.isOnGround() && flyer.getSpeedY() < 0, "occupied flyer lifts off");

        window.clear(sf::Color(39, 48, 59));
        for (int x = 0; x < SCREEN_W; x += BLOCK_SIZE) {
            sf::VertexArray tile(sf::Quads);
            Renderer::appendTile(tile, TEX_SOLID, x, 400);
            Renderer::drawTiles(tile, TEX_SOLID);
        }
        flyer.exitVehicle();
        check(marco.isActive() && flyer.getOccupier() == nullptr && marco.getY() >= 0,
            "vehicle exit restores safe player position");
        marco.placeOnTerrain(level, 420);
        for (auto* player : roster) player->render(0, 0);
        tank.render(0, 0);
        flyer.render(0, 0);
        capture("roster");
        window.close();
    }
    level.freeMap();
}
