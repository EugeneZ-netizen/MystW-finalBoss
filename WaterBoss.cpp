#include "WaterBoss.h"
#include <filesystem>
#include <algorithm>
#include <iostream>
#include "Enemy.h"

namespace fs = std::filesystem;

WaterBoss::WaterBoss(const std::string& assetFolder, float startX, float startY)
    : Enemy(startX, startY, 100, 70.f), currentState(EnemyState::Idle), jumpCooldown(0.f) {

    loadSpecificAssets();
    setState(EnemyState::Idle);
    sprite.setPosition(position);
    originalY = startY;
    std::cout << "[WaterBoss] Initialized at (" << startX << ", " << startY << ")\n";
}

void WaterBoss::loadSpecificAssets() {
    std::map<EnemyState, std::string> stateFolders = {
        { EnemyState::Idle, "Idle" },
        { EnemyState::Running, "Run" },
        { EnemyState::Jumping, "jump_full" },
        { EnemyState::Attacking1, "Attack1" },
        { EnemyState::Attacking2, "Attack2" },
        { EnemyState::Attacking3, "Attack3" },
        { EnemyState::Attacking4, "Attack4" },
        { EnemyState::Attacking5, "Attack5" },
        { EnemyState::Hurt, "Hurt" },
        { EnemyState::Dying, "Die" },
        { EnemyState::Defending, "Defend" },
        { EnemyState::Rolling, "Roll" },
        { EnemyState::Healing, "Heal"}
    };

    for (const auto& [state, folder] : stateFolders) {
        std::string path = "Assets/Enemy/WaterBoss/" + folder;
        Animation anim;
        anim.frameDuration = 0.1f;
        anim.loop = !(state >= EnemyState::Attacking1 && state <= EnemyState::Attacking5)
            && state != EnemyState::Dying && state != EnemyState::Hurt
            && state != EnemyState::Defending && state != EnemyState::Rolling;

        std::vector<fs::directory_entry> entries(fs::directory_iterator(path), {});
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
            return a.path().string() < b.path().string();
            });

        for (const auto& entry : entries) {
            auto tex = std::make_shared<sf::Texture>();
            if (tex->loadFromFile(entry.path().string())) {
                anim.textureFrames.push_back(tex);
            }
        }

        animations[state] = anim;
    }
}

void WaterBoss::takeDamage(int damage) {
    if (isDefending) {
        damage /= 2;
    }

    Enemy::takeDamage(damage);

    if (health <= 0 && currentState != EnemyState::Dying) {
        setState(EnemyState::Dying);
        return;
    }

    if (isAlive && currentState != EnemyState::Dying) {
        isHurting = true;
        hurtTimer.restart();
        setState(EnemyState::Hurt);
        std::cout << "[WaterBoss] B? Hurt!\n";
    }
}

void WaterBoss::setState(EnemyState newState) {
    if (currentState == newState) return;
    currentState = newState;
    currentFrame = 0;
    animationTimer = 0.f;

    if (animations.count(currentState) && !animations[currentState].textureFrames.empty()) {
        sprite.setTexture(*animations[currentState].textureFrames[0]);
    }
}

void WaterBoss::performAttackLogic(const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) {
    float dist = std::abs(playerPos.x - position.x);

    if (dist < 400.f && !isDefending && !isRolling && defendClock.getElapsedTime().asSeconds() > 4.f) {
        int choice = rand() % 2;
        if (choice == 0) {
            setState(EnemyState::Defending);
            isDefending = true;
            defendClock.restart();
        }
        else {
            setState(EnemyState::Rolling);
            isRolling = true;
            rollClock.restart();
        }
    }
}

void WaterBoss::update(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox)
{
    Enemy::update(deltaTime, playerPos, {});

    if (!isAlive || currentState == EnemyState::Dying) return;

    updateAI(deltaTime, playerPos, playerHitBox);
}

void WaterBoss::updateAI(float dt, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) {
    float dist = std::abs(playerPos.x - position.x);
    updateFacingDirection(playerPos);

    if (retreatingToHeal) {
        float rollSpeed = 400.f; 
        position.x -= direction * rollSpeed * dt; 
        sprite.setPosition(position);

        if (rollClock.getElapsedTime().asSeconds() > 1.0f) {
            retreatingToHeal = false;
            isHealing = true;
            setState(EnemyState::Healing);
            healTimer.restart();
            std::cout << "[WaterBoss] B?t ??u h?i máu sau khi retreat\n";
        }
        return;
    }

    if (isHealing) {
        if (healTimer.getElapsedTime().asSeconds() > 3.0f) {
            health = std::min(maxHealth, health + 20); 
            isHealing = false;
            setState(EnemyState::Idle);
            healCooldownClock.restart();
            std::cout << "[WaterBoss] Heal hoàn t?t\n";
        }
        return;
    }


    if (isHurting) {
        if (hurtTimer.getElapsedTime().asSeconds() > 0.3f) {
            isHurting = false;
            setState(EnemyState::Idle);
        }
        sprite.setPosition(position);
        return;
    }

    if (health < 0.6f * maxHealth && healCooldownClock.getElapsedTime().asSeconds() > 8.f) {
        retreatingToHeal = true;
        rollClock.restart();
        setState(EnemyState::Rolling);
        std::cout << "[WaterBoss] Retreat ?? chu?n b? Heal vì máu y?u\n";
        return;
    }

    if (isDefending) {
        if (defendClock.getElapsedTime().asSeconds() > 3.f) {
            isDefending = false;
            setState(EnemyState::Idle);
        }
        sprite.setPosition(position);
        return;
    }

    if (isRolling) {
        float rollSped = 300.f;
        float duration = 2.0f;

        position.x += direction * rollSped * dt;
        sprite.setPosition(position);
        if (rollClock.getElapsedTime().asSeconds() > duration) {
            isRolling = false;
            setState(EnemyState::Idle);
            std::cout << "[WaterBoss] K?t thúc Roll\n";
        }
        return;
    }

    if (attackPatternClock.getElapsedTime().asSeconds() > 5.f) {
        setState(EnemyState::Attacking5);
        attackPatternClock.restart();
        std::cout << "[WaterBoss] S? d?ng chiêu cu?i ATTACK5\n";
        return;
    }

    jumpCooldown -= dt;
    if (jumpCooldown < 0.f) jumpCooldown = 0.f;

    if (!isJumping && jumpCooldown <= 0.f && playerPos.y + 300.f < position.y) {
        isJumping = true;
        jumpTimer = 0.f;
        atJumpPeak = false;
        isFalling = false;
        originalY = position.y;
        lastPlayerTargetPos = playerPos;
        jumpCooldown = 2.0f;
        std::cout << "[WaterBoss] B?t ??u nh?y khi th?y Player nh?y\n";
        return;
    }

    if (isJumping) {
        jumpTimer += dt;
        const float jumpHeight = 180.f;
        const float jumpDuration = 1.0f;
        float ratio = std::min(1.f, jumpTimer / jumpDuration);

        if (!atJumpPeak) {
            position.y = originalY - std::sin(ratio * 3.1415f) * jumpHeight;
            sprite.setPosition(position);
            if (currentState != EnemyState::Jumping) {
                setState(EnemyState::Jumping);
                currentFrame = 0;
                animationTimer = 0.f;
            }
            if (ratio >= 0.5f) {
                atJumpPeak = true;
                setState(EnemyState::Attacking4);
                currentFrame = 0;
                animationTimer = 0.f;
                attackDelayClock.restart();
                std::cout << "[WaterBoss] ??n ??nh ? th?c hi?n Attack4\n";
            }
        }
        else if (atJumpPeak && !isFalling) {
            if (attackDelayClock.getElapsedTime().asSeconds() > 1.0f) {
                isFalling = true;
                jumpTimer = 0.f;
                std::cout << "[WaterBoss] R?i xu?ng\n";
            }
        }
        else if (isFalling) {
            float fallRatio = std::min(1.f, jumpTimer / jumpDuration);
            float angle = 3.1415f / 2.f + fallRatio * (3.1415f / 2.f);
            position.y = originalY - std::sin(angle) * jumpHeight;
            sprite.setPosition(position);

            if (currentState != EnemyState::Jumping) {
                setState(EnemyState::Jumping);
                currentFrame = 3;
                animationTimer = 0.f;
            }

            if (fallRatio >= 1.f) {
                isJumping = false;
                isFalling = false;
                atJumpPeak = false;
                position.y = originalY;
                sprite.setPosition(position);
                setState(EnemyState::Idle);
                std::cout << "[WaterBoss] ?ã ti?p ??t\n";
            }
        }
        return;
    }

    // Tránh boss hành ??ng khi player quá xa
    if (dist > 1000.f) {
        setState(EnemyState::Idle);
        sprite.setPosition(position);
        return;
    }

    if (dist < 100.f) {
        setState(EnemyState::Attacking1);
    }
    else if (dist < 300.f) {
        setState(EnemyState::Attacking2);
    }
    else if (dist < 500.f) {
        setState(EnemyState::Attacking3);
    }
    else {
        setState(EnemyState::Running);
        position.x += direction * speed * dt;
        sprite.setPosition(position);
    }
}

void WaterBoss::animate(float deltaTime) {
    if (animations.find(currentState) == animations.end()) return;
    const Animation& anim = animations[currentState];
    if (anim.textureFrames.empty()) return;

    animationTimer += deltaTime;

    if (animationTimer >= anim.frameDuration) {
        animationTimer -= anim.frameDuration;
        currentFrame++;

        if (currentFrame >= static_cast<int>(anim.textureFrames.size())) {
            if (anim.loop) {
                currentFrame = 0;
            }
            else {
                currentFrame = static_cast<int>(anim.textureFrames.size()) - 1;
                if (currentState >= EnemyState::Attacking1 && currentState <= EnemyState::Attacking5 && !isJumping) {
                    setState(EnemyState::Idle);
                }
            }
        }

        sprite.setTexture(*anim.textureFrames[currentFrame]);
    }

    sprite.setPosition(position);
}

void WaterBoss::draw(sf::RenderWindow& window) {
    if (!isAlive && currentState != EnemyState::Dying) return;

    Enemy::draw(window);

    sf::Vector2f barPos = sprite.getPosition();  // v? trí boss
    barPos.y -= sprite.getGlobalBounds().height + 20.f; // phía trên ??u boss

    float barWidth = 150.f;
    float barHeight = 20.f;

    float healthRatio = static_cast<float>(health) / static_cast<float>(maxHealth);
    float currentWidth = barWidth * healthRatio;

    sf::RectangleShape border(sf::Vector2f(barWidth, barHeight));
    border.setPosition(barPos);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color::Yellow);
    border.setOutlineThickness(2.f);

    sf::RectangleShape healthBar(sf::Vector2f(currentWidth, barHeight));
    healthBar.setPosition(barPos);
    healthBar.setFillColor(sf::Color::Blue);

    window.draw(border);
    window.draw(healthBar);
}


sf::FloatRect WaterBoss::getHitBox() const {
    return sprite.getGlobalBounds();
}

EnemyState WaterBoss::getCurrentState() const {
    return currentState;
}
