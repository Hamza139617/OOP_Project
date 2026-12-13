#pragma once
#include <SFML/Graphics.hpp>
#include <string>
namespace missionScreen
{
void label(sf::RenderTarget &target, const std::string &text, float x, float y, unsigned size, sf::Color color);
void panel(sf::RenderTarget &target, float x, float y, float w, float h, sf::Color color);
void hud(sf::RenderTarget &target, const std::string &soldier, int lives, int hp, int maximum, int score,
         const std::string &weapon, int ammo, int grenades, bool fireBomb, const std::string &objective, int stage,
         bool developer, int saturation);
void transition(sf::RenderTarget &target, int cleared, int next, float remaining, bool campaign, bool victory);
void menuArt(sf::RenderTarget &target, float time);
} // namespace missionScreen
