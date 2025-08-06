#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

enum class AnimationType {
    TextureSheet,  // dùng sprite sheet + frameRect
    TextureList    // dùng t?ng file .png riêng bi?t (LeafBoss)
};

struct Animation {
    AnimationType type = AnimationType::TextureSheet;

    std::shared_ptr<sf::Texture> sheet;
    std::vector<sf::IntRect> frames;

    std::vector<std::shared_ptr<sf::Texture>> textureFrames; // dành cho ki?u TextureList

    float frameDuration = 0.1f;
    bool loop = true;
};


struct AnimSheetInfo
{
    const char* filename;
    int frameWidth;
    int frameHeight;
    int frameCount;
    float frameDuration;
    bool loop;
};