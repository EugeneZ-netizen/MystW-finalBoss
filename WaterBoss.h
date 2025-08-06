#pragma once
#include "Enemy.h"
#include <map>
#include <vector>
#include <memory>

class WaterBoss : public Enemy {
public:
    WaterBoss(const std::string& assetFolder, float startX, float startY);

    void update(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) override;
    void updateAI(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) override;
    void performAttackLogic(const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) override; 
    void loadSpecificAssets() override;

    void animate(float deltaTime) override;
    void draw(sf::RenderWindow& window) override;
    sf::FloatRect getHitBox() const override;

    EnemyState getCurrentState() const;
private:
    void setState(EnemyState newState);
    void takeDamage(int damage) override;

    sf::Clock attackPatternClock;
    sf::Clock defendClock;
    sf::Clock rollClock;

    bool isDefending = false;
    bool isRolling = false;
    bool isJumping = false;
    bool isFalling = false;
    bool atJumpPeak = false;
    float jumpTimer = 0.f;
    float originalY = 0.f;
    float jumpCooldown = 0.f;
    sf::Clock attackDelayClock;
    sf::Vector2f lastPlayerTargetPos;
    bool isHealing = false;
    bool retreatingToHeal = false;     
    sf::Clock healTimer;
    sf::Clock healCooldownClock;      


    EnemyState currentState;
    float animationTimer = 0.f;
    int currentFrame = 0;
};
