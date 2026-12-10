#pragma once
#include <SFML/Graphics.hpp>
#include <map>
#include <string>

// All instances use the same immutable sprite sheets.
inline const sf::Texture &gameTexture(const std::string &path)
{
    static std::map<std::string, sf::Texture> textures;
    auto [entry, inserted] = textures.try_emplace(path);
    if (inserted)
        entry->second.loadFromFile(path);
    return entry->second;
}
