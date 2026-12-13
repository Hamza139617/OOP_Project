#include "MissionDisplay.h"
#include "GameTextures.h"
#include "Renderer.h"
#include <algorithm>
#include <cmath>
namespace missionScreen
{
const sf::Color ink(11, 21, 29, 225), amber(248, 187, 81), light(232, 238, 225), muted(157, 185, 178);
void panel(sf::RenderTarget &t, float x, float y, float w, float h, sf::Color color)
{
    sf::RectangleShape shape({w, h});
    shape.setPosition(x, y);
    shape.setFillColor(color);
    t.draw(shape);
}
void label(sf::RenderTarget &t, const std::string &s, float x, float y, unsigned size, sf::Color color)
{
    sf::Text text(s, Renderer::font, size);
    text.setFillColor(color);
    text.setPosition(std::round(x), std::round(y));
    t.draw(text);
}
void hud(sf::RenderTarget &t, const std::string &name, int lives, int hp, int maximum, int score,
         const std::string &gun, int ammo, int grenades, bool fireBomb, const std::string &objective, int stage,
         bool developer, int saturation)
{
    panel(t, 18, 16, 326, 77, ink);
    panel(t, 18, 16, 4, 77, amber);
    label(t, name, 33, 22, 20, light);
    label(t, "LIVES " + std::to_string(lives), 145, 28, 12, amber);
    label(t, "FOOD " + std::to_string(saturation), 242, 28, 11, sf::Color(129,212,167));
    panel(t, 34, 52, 284, 5, sf::Color(58, 74, 72));
    panel(t, 34, 52, 284.f * std::clamp(float(hp) / std::max(1, maximum), 0.f, 1.f), 5,
          sf::Color(129, 212, 167));
    const bool missiles = gun=="FLYER" || gun=="MARINER" || gun=="AMPHIBIAN";
    label(t, gun + " " + (ammo < 0 ? "INF" : std::to_string(ammo)), 34, 66, 12, muted);
    if (!missiles) {
        sf::Sprite icon(gameTexture("Sprites/grenade-effects.png"), {fireBomb ? 56 : 0, 96, 56, 48});
        icon.setOrigin(28, 24);
        icon.setScale(.7f, .7f);
        icon.setPosition(190, 73);
        t.draw(icon);
    }
    const char* ordnance = missiles ? "MSL " : fireBomb ? "FIRE " : "G ";
    label(t, ordnance + std::to_string(grenades), 208, 66, 12, grenades ? amber : muted);
    panel(t, 802, 16, 460, 77, ink);
    panel(t, 802, 16, 460, 2, amber);
    label(t, "MISSION " + std::to_string(stage) + "    SCORE " + std::to_string(score), 817, 26, 14, amber);
    label(t, objective, 817, 58, 11, light);
    label(t, developer ? "DEV   F1 HELP" : "F1 HELP", 20, 691, 11, light);
}
void transition(sf::RenderTarget &t, int cleared, int next, float remaining, bool campaign, bool victory)
{
    const float opacity = std::clamp(std::min((2.65f - remaining) * 4.5f, remaining * 4.f), 0.f, 1.f);
    auto fade = [&](sf::Color c)
    {
        c.a = sf::Uint8(c.a * opacity);
        return c;
    };
    panel(t, 0, 0, SCREEN_W, SCREEN_H, fade(sf::Color(7, 14, 21, 203)));
    panel(t, 0, 256, SCREEN_W, 193, fade(ink));
    panel(t, 148, 277, 82, 4, fade(amber));
    label(t,
          cleared > 0 ? (campaign && !victory ? "CAMPAIGN QUOTA CLEARED"
                                              : "LEVEL " + std::to_string(cleared) + " CLEARED")
                      : "PEREGRINE FALCON STRIKE FORCE",
          149, 301, 17, fade(amber));
    label(t,
          victory     ? "MISSION COMPLETE"
          : next == 4 ? "BOSS LEVEL STARTED"
                      : "LEVEL " + std::to_string(next) + " STARTED",
          145, 344, 39, fade(light));
}
void menuArt(sf::RenderTarget &t, float seconds)
{
    const auto &image = gameTexture("Sprites/level1Biome1.png");
    if (!image.getSize().x)
        return;
    sf::Sprite scene(image);
    auto dim = image.getSize();
    float scale = std::max((SCREEN_W + 80.f) / dim.x, float(SCREEN_H) / dim.y);
    scene.setScale(scale, scale);
    scene.setPosition(-28.f - 18.f * std::sin(seconds * .07f), 0);
    scene.setColor({153, 173, 181});
    t.draw(scene);
    const sf::Vertex shade[] = {{{0, 0}, sf::Color(7, 14, 23, 250)},
                                {{0, 720}, sf::Color(7, 14, 23, 249)},
                                {{1280, 0}, sf::Color(7, 14, 23, 90)},
                                {{1280, 720}, sf::Color(7, 14, 23, 135)}};
    t.draw(shade, 4, sf::TriangleStrip);
    const auto &tank = gameTexture("Sprites/metal_slug_forward.png");
    sf::Sprite slug(tank, {0, 0, 58, 55});
    slug.setScale(3.7f, 3.7f);
    slug.setPosition(846, 364);
    t.draw(slug);
}
} // namespace missionScreen
