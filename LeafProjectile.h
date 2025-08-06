#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "LeafAttackType.h" 

enum class ProjectileState {
    Flying,
    Impacting,
    Idle
};


class LeafProjectile {
public:
    LeafProjectile(const std::vector<std::shared_ptr<sf::Texture>>& frames,
        const sf::Vector2f& spawnPos,
        const sf::Vector2f& velocity,
        float frameDuration,
        LeafAttackType type = LeafAttackType::Attack2_Poison);
    bool isFinished() const;
    LeafAttackType getType() const { return type; }
    void update(float deltaTime);
    void draw(sf::RenderWindow& window) const;
    void setTargetY(float y) { targetY = y; hasTargetY = true; }
    bool isOutOfBounds() const { return !alive || sprite.getPosition().y > 2000.f; }
    void setImpactFrames(const std::vector<std::shared_ptr<sf::Texture>>& frames) {
        impactFrames = frames;
    }
    sf::FloatRect getBounds() const;
    sf::FloatRect getHitBox() const;
    sf::Vector2f getPosition() const { return sprite.getPosition(); }
    void setVelocity(const sf::Vector2f& v) { velocity = v; }
    bool hasConvertedToDiagonal = false;
    bool hasHitPlayer() const;
    void setHitPlayer(bool value);

    void kill() { alive = false; }
    bool isDead() const { return !alive; }
    bool hasTriggeredDownward() const { return triggeredDownward; }
    sf::Vector2f getTriggerDownwardPosition() const { return triggerDownwardAt; }

private:
    LeafAttackType type;
    int impactFrame = 0;
    float impactTimer = 0.f;
    float impactFrameDuration = 0.08f;
    float timeSinceImpact = 0.f;
    sf::Sprite sprite;
    std::vector<std::shared_ptr<sf::Texture>> frames;
    sf::Vector2f velocity;
    float frameDuration;
    float elapsedTime = 0.f;
    int currentFrame = 0;
    bool hasTargetY = false;
    float targetY = 0.f;
    bool alive = true;
    bool hitPlayer = false;
    std::vector<std::shared_ptr<sf::Texture>> impactFrames;
    ProjectileState state = ProjectileState::Flying;
    sf::Vector2f triggerDownwardAt;
    bool triggeredDownward = false;
};
