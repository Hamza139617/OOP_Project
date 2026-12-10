// Link this scenario executable with the game's Debug x64 objects, excluding Source.obj.
#include "Game.h"
#include "Enemy.h"
#include "Renderer.h"
#include "Wingman.h"
#include "MissionDisplay.h"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{
constexpr float tick = 1.f / 60.f;
void require(bool ok, const char *msg)
{
    if (!ok)
        throw std::runtime_error(msg);
    std::cout << "PASS " << msg << '\n';
}
void capture(sf::RenderWindow &window, const std::filesystem::path &file)
{
    sf::Texture pixels;
    pixels.create(SCREEN_W, SCREEN_H);
    pixels.update(window);
    if (!pixels.copyToImage().saveToFile(file.string()))
        throw std::runtime_error("capture failed");
    window.display();
}
} // namespace

struct MissionScenarios
{
    static void run(sf::RenderWindow &window, const std::filesystem::path &results)
    {
        PlayState game(SURVIVAL, true);
        auto &em = *game.entityManager;
        auto &level = *game.levelManager->getCurrentLvl();
        auto &marco = *game.playableCharacter;
        auto *contact = new rebelSoldier();
        contact->placeOnTerrain(level, marco.getX());
        marco.placeOnTerrain(level, contact->getX());
        em.add(contact);
        game.update(tick);
        require(marco.lives == 1 && marco.isActive(),
                "enemy contact consumes exactly one life and respawns the soldier");
        for (int i = 0; i < 35; ++i)
            game.update(tick);
        require(marco.lives == 1, "respawn grace prevents repeated loss during overlap");
        marco.grenades = 3;
        game.switchSoldier();
        require(game.playableCharacter->getType() == 1 && game.playableCharacter->grenades == 10,
                "Tarma has independent base stats");
        game.switchSoldier();
        require(game.playableCharacter->grenades == 20, "Eri starts with double grenades");
        game.switchSoldier();
        game.switchSoldier();
        require(game.playableCharacter->grenades == 3 && marco.lives == 1,
                "switching preserves character inventory and lives");
        marco.invincible = true;
        game.summon(false);
        require(em.getEntity(em.getCount() - 1)->getType() == 90, "fusion companion enters mission");
        const auto restored = MissionArchive::save(game);
        for (int i = 0; i < 18; ++i)
            game.update(tick);
        MissionArchive::restore(game, restored);
        require(MissionArchive::save(game) == restored,
                "rewind restores roster, enemies, projectiles, timers, and terrain");
        for (int i = 0; i < 40; ++i)
        {
            game.timeline.capture(game);
            game.update(tick);
        }
        game.timeline.rewind();
        while (game.timeline.reversing())
            game.timeline.stepBack(game);
        require(game.timeline.branchNumber() == 2, "rewind creates an alternate timeline");
        game.timeline.switchBranch(game);
        require(game.timeline.branchNumber() == 1, "prior timeline tip can be revisited");
        // Drain the predefined schedule, then complete it at the boundary to exercise the real transition.
        for (int i = 0; i < 250; ++i)
            game.spawner.update(4, marco.getX());
        require(!game.spawner.wavesRemaining(),
                "periodic survival arrivals exhaust the predetermined level schedule");
        bool submarine = false, tara = false, para = false, grenadier = false, extraVehicle = false;
        for (int i = 0; i < em.getCount(); ++i)
        {
            auto *e = em.getEntity(i);
            submarine |= e->getType() == 72;
            tara |= e->getType() == 71;
            para |= e->landedPara;
            grenadier |= e->getType() == 31;
            extraVehicle |= e->isVehicle() && !e->isEnemy() && e->entityId > 20;
            if (e->isEnemy())
                e->setActive(false);
        }
        require(submarine && tara && para && grenadier && extraVehicle,
                "survival deploys all special enemy groups and periodic player vehicles");
        game.playableCharacter->placeOnTerrain(level,
                                               level.width * BLOCK_SIZE - game.playableCharacter->getW());
        game.training = false;
        game.sounds = std::make_unique<MissionSounds>();
        game.sounds->init();
        game.update(tick);
        require(game.stage() == 1 && game.transitionTime > 2 && game.clearedStage == 1,
                "level one clear enters the level two transition");
        for (int i = 0; i < 38; ++i)
            game.update(tick);
        window.clear();
        game.render(window);
        capture(window, results / "level-transition.png");
        for (int i = 0; i < 160; ++i)
            game.update(tick);
        window.clear();
        game.render(window);
        capture(window, results / "survival-hud.png");
        game.training = true;
        PlayState campaign(CAMPAIGN, true);
        auto *terrain = campaign.levelManager;
        auto *map = terrain->getCurrentLvl();
        for (int col : {-1000000, -460, 460, 1000000})
        {
            auto *p = campaign.getPlayerSoldier();
            p->placeOnTerrain(*map, col * BLOCK_SIZE);
            require(p->isOnGround() && p->getX() == col * BLOCK_SIZE,
                    "campaign supports signed million-block terrain coordinates");
            require(map->getBlock(col, map->height - 1) == BLOCK_INDESTRUCTIBLE,
                    "campaign bedrock remains solid");
        }
        const int col = -460, row = map->groundRow(col);
        terrain->destroyBlocks(col, row, 1);
        require(map->getBlock(col, row) == BLOCK_AIR,
                "blast removes solid voxels at negative world coordinates");
        terrain->generateCompaignPart(-460 / CHUNK_W);
        map->groundRow(1000000);
        require(map->getBlock(col, row) == BLOCK_AIR, "terrain changes survive streaming and revisiting");
        require(map->getBlock(col, map->height - 1) == BLOCK_INDESTRUCTIBLE, "blast leaves bedrock intact");
        // Enter the boss arena with a clean world, then resolve damage through the projectile system.
        PlayState bossRun(SURVIVAL, true);
        auto &arena = *bossRun.entityManager;
        auto *pilot = bossRun.getPlayerSoldier();
        pilot->invincible = true;
        for (int i = 0; i < arena.getCount(); ++i)
            if (arena.getEntity(i) != pilot)
                arena.getEntity(i)->setActive(false);
        arena.cleanup(pilot);
        bossRun.currentLevel = 3;
        bossRun.levelManager->loadLvl(3);
        auto &battlefield = *bossRun.levelManager->getCurrentLvl();
        bossRun.spawner.init(&arena, &battlefield);
        bossRun.spawner.populate(3);
        auto currentBoss = [&]() -> Entity *
        {
            for (int i = 0; i < arena.getCount(); ++i)
            {
                auto *e = arena.getEntity(i);
                if (e->isActive() && e->isBoss())
                    return e;
            }
            return nullptr;
        };
        auto strike = [&](Entity *boss, int dmg)
        {
            require(boss != nullptr, "boss form has entered its arena");
            const auto b = boss->getBounds();
            pilot->outgoing.push_back({AttackKind::Knife, float(b.x + b.width / 2), float(b.y + b.height / 2),
                                       0, 0, float(dmg), 0, .02f});
            arena.update(tick, &battlefield);
        };
        for (int phase = 0; phase < 3; ++phase)
        {
            pilot->placeOnTerrain(battlefield, phase * 800 + 180);
            for (int t = 0; t < 150 && !currentBoss(); ++t)
                bossRun.spawner.update(tick, pilot->getX());
            auto *boss = currentBoss();
            require(boss && boss->getType() == 80 + phase, "boss encounters occur in biome order");
            strike(boss, 16);
            require(boss->retreating && boss->getHealth() == 15, "boss retreats with exactly half health");
            for (int t = 0; t < 145; ++t)
                bossRun.spawner.update(tick, pilot->getX());
        }
        pilot->placeOnTerrain(battlefield, 2500);
        for (int t = 0; t < 125; ++t)
            bossRun.spawner.update(tick, pilot->getX());
        std::array<bool, 3> seen{};
        for (int form = 0; form < 3; ++form)
        {
            auto *boss = currentBoss();
            require(boss && boss->fused, "fused boss uses a live form");
            seen[boss->getType() - 80] = true;
            strike(boss, 50);
            bossRun.spawner.update(tick, pilot->getX());
        }
        require(seen[0] && seen[1] && seen[2] && bossRun.spawner.bossCleared(),
                "all three independent fused health pools must be defeated");
        ScoreEntry entry;
        entry.init("TEST", 765, "CAMPAIGN", 3, true);
        auto scoreFile = results / "scores.csv";
        {
            std::ofstream out(scoreFile);
            entry.writeTo(out);
        }
        char line[256]{};
        {
            std::ifstream in(scoreFile);
            in.getline(line, 256);
        }
        ScoreEntry read;
        require(read.readFrom(line) && read.totalScore == 765 && read.level == 3 && read.flawless &&
                    std::string(read.gameMode) == "CAMPAIGN",
                "completed runs keep mode, score, level and flawless flag on disk");
        PlayerStyle style, loaded;
        require(style.load("profile-schema.csv"), "fingerprint schema loads");
        StyleInput human;
        human.movement = -1;
        human.shoot = true;
        for (int i = 0; i < 650; ++i)
            style.observe(human);
        require(style.save(results / "profile.csv") && loaded.load(results / "profile.csv"),
                "learned style exports and imports");
        auto autopilot = loaded.imitate(300, false);
        require(autopilot.movement == -1 && autopilot.shoot,
                "imported fingerprint reproduces retreat-and-shoot behavior");
        sf::SoundBuffer ref;
        require(ref.loadFromFile("Sprites/ValarMorghulis.wav"), "voice reference loads");
        std::vector<sf::Int16> samples(ref.getSamples(), ref.getSamples() + ref.getSampleCount());
        auto sig = missionAudio::fingerprint(samples, ref.getSampleRate());
        require(missionAudio::similarity(sig, sig) > .9f && missionAudio::similarity(sig, {}) == 0,
                "voice matcher accepts reference and rejects silence");
        double before = 0, after = 0;
        for (size_t i = 0; i < samples.size(); ++i)
        {
            samples[i] = sf::Int16(16000 * std::sin(2 * 3.14159265 * 6000 * i / 44100));
            before += double(samples[i]) * samples[i];
        }
        missionAudio::lowPass(samples.data(), samples.size(), 1, 44100);
        for (auto v : samples)
            after += double(v) * v;
        require(after < before * .05, "underwater FFT filter removes high-frequency energy");
    }
};
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    try
    {
        sf::RenderWindow window(sf::VideoMode(SCREEN_W, SCREEN_H), "Mission scenario checks", sf::Style::None);
        window.setVisible(false);
        require(Renderer::init(&window, "Sprites/", "Sprites/ARCADE_N.TTF"), "assets and font load");
        MissionScenarios::run(window, argv[1]);
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
