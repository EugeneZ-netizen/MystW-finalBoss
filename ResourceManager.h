#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <map>
#include <memory>

class ResourceManager {
public:
    static ResourceManager& getInstance();

    std::vector<std::shared_ptr<sf::Texture>> loadFramesFromFolder(const std::string& folderPath, float scale = 1.f);

private:
    ResourceManager() = default;
    std::map<std::string, std::shared_ptr<sf::Texture>> textureCache;
};
