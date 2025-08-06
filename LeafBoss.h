#pragma once
#include "Enemy.h"
#include "LeafProjectile.h"
#include "LeafAttackType.h" 
#include <map>
#include <vector>
#include <memory>
#include "Player.h"

//enum class LeafAttackType {
    //Attack1,
    //Attack2_Poison,
    //Attack2_Entangle,
    //Attack3_Rain,
    //Attack3_Impact, 
    //Attack4_Downward,
    //Attack5_Beam
//};

class LeafBoss : public Enemy {
public:
    LeafBoss(const std::string& assetFolder, float startX, float startY);
    void updateAI(float dt, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox, Player& player);
    void updateAI(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) override;

    void animate(float deltaTime) override;
    void draw(sf::RenderWindow& window) override;
    sf::FloatRect getHitBox() const override;
    const std::vector<LeafProjectile>& getProjectiles() const;
    EnemyState getCurrentState() const;
    bool isAlive = true;
    void update(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox, Player& player);
    //Player* linkedPlayer = nullptr;
private:
    void loadSpecificAssets();
    void loadProjectileAssets(const std::string& baseFolder);
    void performAttackLogic(const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox);
    void shootProjectile(LeafAttackType type, const sf::Vector2f& target);
    void takeDamage(int damage) override;
    void createRainProjectiles(const sf::Vector2f& playerPos);
    void setState(EnemyState newState);
    float originalY = 0.f;
    int getAttackDamage(LeafAttackType type) const;
    //void onProjectileHitPlayer(LeafAttackType type, Player& player);
    std::map<LeafAttackType, std::vector<std::shared_ptr<sf::Texture>>> projectileTextures;
    std::vector<LeafProjectile> projectiles;
    bool shotThisAttack = false;
    sf::Vector2f lastPlayerTargetPos;

    LeafAttackType currentAttack;
    sf::Clock hurtTimer;

    sf::Clock attackPatternClock;
    sf::Clock projectileCooldown;
    bool isJumping;
    bool isDefending = false;
    bool isRolling = false;
    sf::Clock defendClock;
    sf::Clock rollClock;
    float jumpTimer = 0.f;
    bool isHurting = false;
    //float hurtTimer = 0.f;
    const float hurtDuration = 0.3f;
    bool rainingActive = false; 
    bool rainPending = false;
    sf::Clock rainDelayClock;
    sf::Vector2f rainTarget;
    sf::Vector2f startPosition;
    float fallTimer = 0.f;
    bool isFalling = false;
    const float fallDuration = 1.0f;
    bool atJumpPeak = false;
    sf::Clock attackDelayClock;
    bool pendingJumpAfterHurt = false;
};
