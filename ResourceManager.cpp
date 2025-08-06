#include "ResourceManager.h"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

ResourceManager& ResourceManager::getInstance() {
    static ResourceManager instance;
    return instance;
}

std::vector<std::shared_ptr<sf::Texture>> ResourceManager::loadFramesFromFolder(const std::string& folderPath, float scale) {
    std::vector<std::shared_ptr<sf::Texture>> frames;

    try {
        for (const auto& entry : fs::directory_iterator(folderPath)) {
            if (entry.is_regular_file()) {
                std::string path = entry.path().string();

                if (textureCache.find(path) != textureCache.end()) {
                    frames.push_back(textureCache[path]);
                }
                else {
                    auto tex = std::make_shared<sf::Texture>();
                    if (tex->loadFromFile(path)) {
                        tex->setSmooth(true);
                        textureCache[path] = tex;
                        frames.push_back(tex);
                    }
                    else {
                        std::cerr << "Failed to load texture: " << path << std::endl;
                    }
                }
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Error loading frames from " << folderPath << ": " << e.what() << std::endl;
    }

    return frames;
}
