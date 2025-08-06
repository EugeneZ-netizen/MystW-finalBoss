#include "LeafBoss.h"
#include <filesystem>
#include <algorithm>
#include <iostream>
#include "Math.h"
#include "LeafAttackType.h" 
#include "Enemy.h"
#include "Player.h" 

namespace fs = std::filesystem;

float easeInOutQuad(float t) {
    return t < 0.5f ? 2.f * t * t : -1.f + (4.f - 2.f * t) * t;
}

LeafBoss::LeafBoss(const std::string& assetFolder, float startX, float startY)
    : Enemy(startX, startY, 150, 85.0f), currentAttack(LeafAttackType::Attack1), isJumping(false), jumpTimer(0.f), pendingJumpAfterHurt(false) {
    loadSpecificAssets();
    loadProjectileAssets(assetFolder);
    setState(EnemyState::Idle);
    sprite.setPosition(position);
    startPosition = { startX, startY };
    attackPatternClock.restart();
    projectileCooldown.restart();
    originalY = startY;
    std::cout << "[LeafBoss] Constructor ???c g?i - v? trí kh?i t?o: (" << startX << ", " << startY << ")\n";

}

void LeafBoss::loadSpecificAssets() {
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
        { EnemyState::Rolling, "Roll" }

    };

    for (const auto& [state, folder] : stateFolders) {
        std::string path = "Assets/Enemy/LeafBoss/" + folder;
        Animation anim;
        anim.frameDuration = 0.1f;
        anim.loop = (state != EnemyState::Attacking1 && state != EnemyState::Attacking2 &&
            state != EnemyState::Attacking3 && state != EnemyState::Attacking4 &&
            state != EnemyState::Attacking5 && state != EnemyState::Hurt 
            && state != EnemyState::Dying && state != EnemyState::Jumping
            && state != EnemyState::Defending && state != EnemyState::Rolling);
        anim.type = AnimationType::TextureList;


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

    std::cout << "[LeafBoss] Dying frames loaded: " << animations[EnemyState::Dying].textureFrames.size() << std::endl;
}

void LeafBoss::loadProjectileAssets(const std::string& baseFolder) {
    std::map<LeafAttackType, std::string> folders = {
        { LeafAttackType::Attack2_Poison, "/Projectile/Poison" },
        { LeafAttackType::Attack2_Entangle, "/Projectile/Entangle" },
        { LeafAttackType::Attack3_Rain, "/Projectile/Rain" },
        { LeafAttackType::Attack3_Impact, "/Projectile/RainImpact" },
        { LeafAttackType::Attack4_Downward, "/Projectile/Downward" },
        { LeafAttackType::Attack5_Beam, "/Projectile/Beam" }
    };
    std::cout << "[LeafBoss] ?ã load xong các Projectile\n";

    for (const auto& [type, subfolder] : folders) {
        std::vector<std::shared_ptr<sf::Texture>> textures;
        std::string folderPath = baseFolder + subfolder;
        if (!fs::exists(folderPath)) continue;

        std::vector<fs::directory_entry> entries(fs::directory_iterator(folderPath), {});
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
            return a.path().string() < b.path().string();
            });

        for (const auto& entry : entries) {
            auto tex = std::make_shared<sf::Texture>();
            if (tex->loadFromFile(entry.path().string()))
                textures.push_back(tex);
        }
        projectileTextures[type] = textures;
    }
}

void LeafBoss::takeDamage(int damage) {
    if (isDefending) {
        damage /= 2;
        std::cout << "[LeafBoss] Defending! Damage reduced to " << damage << "\n";
    }

    Enemy::takeDamage(damage);

    if (health <= 0 && currentState != EnemyState::Dying) {
        setState(EnemyState::Dying);
        return;
    }

    if (!isJumping && !isFalling && !atJumpPeak) {
        isHurting = true;
        hurtTimer.restart();
        currentAttack = LeafAttackType::Attack4_Downward;
        setState(EnemyState::Hurt);
    }

}


void LeafBoss::performAttackLogic(const sf::Vector2f& playerPos, const sf::FloatRect&) {
    float dist = std::abs(playerPos.x - position.x);
    bool playerIsClose = dist < 100.f;
    bool playerIsMedium = dist < 1000.f;
    bool playerIsFar = dist >= 1000.f;

    if (isJumping) return;

    if (isHurting && !isJumping) {
        isHurting = false;
        isJumping = true;
        jumpTimer = 0.f;
        originalY = position.y;
        lastPlayerTargetPos = playerPos;
        //setState(EnemyState::Jumping);
        currentAttack = LeafAttackType::Attack4_Downward;
        return;
    }

    lastPlayerTargetPos = playerPos;

    if (projectileCooldown.getElapsedTime().asSeconds() < 2.0f) return;

    if (dist < 500.f && !isDefending && defendClock.getElapsedTime().asSeconds() > 3.f) {
        int r = rand() % 2;
        if (r == 0) {
            setState(EnemyState::Defending);
            isDefending = true;
            defendClock.restart();
            std::cout << "[LeafBoss] Enters DEFEND mode!\n";
            return;
        }
        else {
            setState(EnemyState::Rolling);
            isRolling = true;
            rollClock.restart();
            std::cout << "[LeafBoss] Performs ROLL to dodge\n";
            return;
        }
    }

    if (attackPatternClock.getElapsedTime().asSeconds() > 8.f) {
        currentAttack = LeafAttackType::Attack5_Beam;
        attackPatternClock.restart();
    }
    else if (playerIsClose) {
        currentAttack = LeafAttackType::Attack1;
		shotThisAttack = true; // reset để có thể bắn lại
    }
    else if (playerIsFar && !rainingActive && !rainPending) {
        currentAttack = LeafAttackType::Attack3_Rain;
        rainPending = true;
        rainTarget = playerPos;
        rainDelayClock.restart();
        projectileCooldown.restart();
        shootProjectile(currentAttack, playerPos);
		shotThisAttack = true; // reset để có thể bắn lại
    }
    else if (playerIsMedium && !shotThisAttack) {
        currentAttack = (rand() % 2 == 0) ? LeafAttackType::Attack2_Poison : LeafAttackType::Attack2_Entangle;
        shootProjectile(currentAttack, playerPos);
        shotThisAttack = true;
        projectileCooldown.restart();
    }
}

void LeafBoss::shootProjectile(LeafAttackType type, const sf::Vector2f& target) {
    if (projectileTextures.count(type) == 0 || projectileTextures[type].empty()) return;

    sf::Vector2f velocity;
    sf::Vector2f spawn = position;

    switch (type) {
    case LeafAttackType::Attack2_Poison:
    case LeafAttackType::Attack2_Entangle:
        spawn.x -= direction * 5.f;
        spawn.y -= 100.f;
        velocity = { direction * ((type == LeafAttackType::Attack2_Poison) ? 800.f : 900.f), 0.f };
        break;
    case LeafAttackType::Attack3_Rain:
        spawn.x = target.x;
        spawn.y = target.y - 200.f;
        velocity = { 0.f, 600.f };
        break;
    case LeafAttackType::Attack3_Impact:
        spawn.x = target.x;
        spawn.y = target.y - 400.f;
        break;
    case LeafAttackType::Attack4_Downward:
        spawn.x = target.x;
        spawn.y = target.y + 60.f;
        velocity = { 0.f, 0.f };
        break;
    case LeafAttackType::Attack5_Beam:
        spawn.x += direction * 50.f;
        spawn.y = target.y;
        velocity = { direction * 900.f, 0.f };
        break;
    default:
        return;
    }

    LeafProjectile proj(projectileTextures[type], spawn, velocity, 0.07f, type);

    if (type == LeafAttackType::Attack3_Rain) {
        proj.setTargetY(target.y - 60.f);
        proj.setImpactFrames(projectileTextures[LeafAttackType::Attack3_Impact]);
    }

    projectiles.push_back(proj);
}

void LeafBoss::update(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox, Player& player) {

    Enemy::update(deltaTime, playerPos, playerHitBox);

    if (currentState == EnemyState::Dying) return;

    if (isAlive) {
        updateAI(deltaTime, playerPos, playerHitBox, player);
    }

    for (auto& proj : projectiles) {
        proj.update(deltaTime);
    }
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const LeafProjectile& p) {
        return p.isDead() || p.getBounds().left < -200.f || p.getBounds().left > 3000.f || p.getBounds().top > 1200.f;
    }), projectiles.end());
}

void LeafBoss::updateAI(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) {
}

void LeafBoss::updateAI(float dt, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox, Player& player) {
    updateFacingDirection(playerPos);
    performAttackLogic(playerPos, playerHitBox);


    float dist = std::abs(playerPos.x - position.x);

    if (isDefending) {
        if (defendClock.getElapsedTime().asSeconds() > 3.0f) {
            isDefending = false;
            setState(EnemyState::Attacking1);
            //return;
        }
        sprite.setPosition(position);
        return;
    }

    if (isRolling) {
        float rollSpeed = 100.f;
        float duration = 2.0f;

        position.x += direction * rollSpeed * dt;
        sprite.setPosition(position);

        if (rollClock.getElapsedTime().asSeconds() > duration) {
            isRolling = false;
            setState(EnemyState::Attacking1);
            //return;
        }
        return;
    }

    if (isHurting && !isJumping) {
        if (hurtTimer.getElapsedTime().asSeconds() > 0.5f) {
            isHurting = false;
            isJumping = true;
            jumpTimer = 0.f;
            originalY = position.y;
            lastPlayerTargetPos = playerPos;
            setState(EnemyState::Jumping);
            currentAttack = LeafAttackType::Attack4_Downward;
            std::cout << "[LeafBoss] Hurt frame done → now jumping\n";
            return;
        }
        sprite.setPosition(position);
        return;
    }

    if (isJumping) {
        jumpTimer += dt;

        const float jumpHeight = 200.f;
        const float jumpDuration = 1.0f;

        float ratio = jumpTimer / jumpDuration;
        ratio = std::min(1.f, ratio);

        if (!atJumpPeak) {
            position.y = originalY - std::sin(ratio * 3.1415f) * jumpHeight;
            sprite.setPosition(position);
            if (currentState != EnemyState::Jumping) {
                setState(EnemyState::Jumping);
                currentFrame = 0;
                animationTimer = 0.f;
            }
            if (ratio >= 0.5f) {
                std::cout << "[Jump] Đến đỉnh → chuyển sang Attack2\n";
                atJumpPeak = true;
                setState(EnemyState::Attacking4);
                currentFrame = 0;
                shotThisAttack = false;
                attackDelayClock.restart();  // bắt đầu đếm thời gian chờ
            }
        }

        // Sau khi đã Attack2 và chờ xong thì bắt đầu rơi xuống
        else if (atJumpPeak && !isFalling) {
            if (attackDelayClock.getElapsedTime().asSeconds() > 1.0f) {
                std::cout << "[Jump] Attack2 xong → bắt đầu rơi xuống\n";
                isFalling = true;
                jumpTimer = 0.f; // reset lại để tái sử dụng sin cho phần rơi
            }
        }

        // Rơi xuống
        else if (isFalling) {
            jumpTimer += dt;

            const float fallRatio = std::min(1.f, jumpTimer / jumpDuration);
            const float angle = 3.1415f / 2.f + fallRatio * (3.1415f / 2.f);
            position.y = originalY - std::sin(angle) * jumpHeight;
            sprite.setPosition(position);

            // 👉 Đảm bảo đang ở trạng thái Jumping (hiển thị phần còn lại của jump)
            if (currentState != EnemyState::Jumping) {
                setState(EnemyState::Jumping);
                currentFrame = 9; // hoặc frame giữa Jumping tùy độ dài (nếu Jump có 22 frame thì bắt đầu từ 12)
                animationTimer = 0.f;
            }

            if (fallRatio >= 1.f) {
                position.y = originalY;
                sprite.setPosition(position);

                isJumping = false;
                atJumpPeak = false;
                isFalling = false;

                setState(EnemyState::Idle);
                std::cout << "[Fall] Boss đã rơi xuống đúng vị trí gốc\n";
            }
        }


        return;
    }
    else {
        performAttackLogic(playerPos, playerHitBox);
    }

    if (isDefending || isRolling || isJumping || currentState == EnemyState::Dying) {
        return;
    }

    if (dist < 1100.f) {
        switch (currentAttack) {
        case LeafAttackType::Attack1:         setState(EnemyState::Attacking1); break;
        case LeafAttackType::Attack2_Poison:
        case LeafAttackType::Attack2_Entangle:setState(EnemyState::Attacking2); break;
        case LeafAttackType::Attack3_Rain:    setState(EnemyState::Attacking3); break;
        case LeafAttackType::Attack5_Beam:    setState(EnemyState::Attacking5); break;
        default: break;
        }
    }
    else {
        if (currentState != EnemyState::Running) {
            setState(EnemyState::Running);
        }
    }

    if (currentState == EnemyState::Running) {
        position.x += direction * speed * dt;
        sprite.setPosition(position);
    }



    if (rainPending && rainDelayClock.getElapsedTime().asSeconds() > 1.0f) {
        for (int i = -2; i <= 2; ++i) {
            sf::Vector2f spawn = rainTarget;
            spawn.x += i * 30.f;
            spawn.y -= 700.f; 

            sf::Vector2f velocity(0.f, 800.f); 

            for (int i = -2; i <= 2; ++i) {
                sf::Vector2f spawn = rainTarget;
                spawn.x += i * 30.f;
                spawn.y -= 700.f;

                sf::Vector2f velocity(0.f, 800.f);

                LeafProjectile rain(
                    projectileTextures[LeafAttackType::Attack3_Rain],
                    spawn,
                    velocity,
                    0.1f,
                    LeafAttackType::Attack3_Rain
                );

                rain.setTargetY(rainTarget.y - 80.f);

                rain.setImpactFrames(projectileTextures[LeafAttackType::Attack3_Impact]);

                projectiles.push_back(rain);
            }
        }

        projectileCooldown.restart();
        rainPending = false;
    }


    for (auto& proj : projectiles) {
        proj.update(dt);
    }

    for (auto& proj : projectiles) {
        if (proj.getHitBox().intersects(playerHitBox) && !proj.hasHitPlayer()
            && proj.getHitBox().intersects(playerHitBox)) {
            LeafAttackType type = proj.getType();
            int damage = getAttackDamage(proj.getType());
            proj.setHitPlayer(true);     // ✅ Đánh dấu đã gây damage

            switch (type) {
            case LeafAttackType::Attack3_Impact:
                player.takeDamage(damage);
                proj.setHitPlayer(true);
                std::cout << "[HIT] Player hit by RainImpact! Damage = " << damage << "\n";
                proj.kill(); 
                break;

            case LeafAttackType::Attack2_Poison:
            case LeafAttackType::Attack2_Entangle:
                player.takeDamage(damage);
                std::cout << "[HIT] Player hit by Poison/Entangle! Damage = " << damage << "\n";
                proj.setHitPlayer(true);
                proj.kill(); 
                break;

            case LeafAttackType::Attack1:
                player.takeDamage(damage);
                proj.setHitPlayer(true);
                std::cout << "[HIT] Player hit by Attack1! Damage = " << damage << "\n";
                proj.kill(); 
                break;

            case LeafAttackType::Attack4_Downward:
                player.takeDamage(damage);
                proj.setHitPlayer(true);
                std::cout << "[HIT] Player hit by Downward! Damage = " << damage << "\n";
                break;
        
            default:
                break;
            }
        }
    }

    // Sau khi update xong, ki?m tra n?u Downward ?ã chuy?n sang Diagonal
    std::vector<LeafProjectile> newProjectiles;

    for (auto& proj : projectiles) {
        if (proj.hasTriggeredDownward()) {
            shootProjectile(LeafAttackType::Attack4_Downward, proj.getTriggerDownwardPosition());
        }
    }

    // Thêm vào danh sách chính
    projectiles.insert(projectiles.end(), newProjectiles.begin(), newProjectiles.end());


    //projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const LeafProjectile& p) {
        //return p.isDead() || p.getBounds().left < -200.f || p.getBounds().left > 3000.f || p.getBounds().top > 1200.f;
        //}), projectiles.end());

    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const LeafProjectile& p) {
        if (p.getBounds().top > 1200.f) {
        }
        return p.isDead() || p.getBounds().left < -200.f || p.getBounds().left > 3000.f || p.getBounds().top > 1200.f;
        }), projectiles.end());

    // Ki?m tra n?u toàn b? Rain và Impact ?ã k?t thúc ? cho phép dùng Attack3 ti?p
    bool allRainGone = std::none_of(projectiles.begin(), projectiles.end(), [](const LeafProjectile& p) {
        return p.getType() == LeafAttackType::Attack3_Rain || p.getType() == LeafAttackType::Attack3_Impact;
        });

    if (rainingActive && allRainGone) {
        rainingActive = false;
    }

}

void LeafBoss::createRainProjectiles(const sf::Vector2f& playerPos) {
    for (int i = -2; i <= 2; ++i) {
        sf::Vector2f spawn = playerPos;
        spawn.x += i * 30.f;
        spawn.y = playerPos.y - 700.f;

        sf::Vector2f velocity(0.f, 800.f);

        LeafProjectile rain(projectileTextures[LeafAttackType::Attack3_Rain], spawn, velocity, 0.1f, LeafAttackType::Attack3_Rain);

        // ?? Gán v? trí r?i m?c tiêu
        float targetY = playerPos.y - 80.f;
        rain.setTargetY(targetY);

        // ?? Gán hi?u ?ng cây m?c
        rain.setImpactFrames(projectileTextures[LeafAttackType::Attack3_Impact]);

        projectiles.push_back(rain);
    }

}

void LeafBoss::animate(float deltaTime) {
    if (animations.find(currentState) == animations.end()) return;
    const Animation& anim = animations[currentState];
    if (anim.textureFrames.empty()) return;

    animationTimer += deltaTime;

    std::cout << "[Animate] State: " << static_cast<int>(currentState)
        << ", Frame: " << currentFrame
        << ", Timer: " << animationTimer
        << " / " << anim.frameDuration
        << ", Loop: " << anim.loop << "\n";

    if (animationTimer >= anim.frameDuration) {
        animationTimer -= anim.frameDuration;
        //animationTimer = 0.1f;
        currentFrame++;

        if (currentFrame >= static_cast<int>(anim.textureFrames.size())) {
            if (anim.loop) {
                currentFrame = 0;
            }
            else {
                currentFrame = static_cast<int>(anim.textureFrames.size()) - 1;

                // Ch? reset n?u không ph?i Jumping (Jumping x? lý riêng ? updateAI)
                if (currentState >= EnemyState::Attacking1 && currentState <= EnemyState::Attacking5) {
                    setState(EnemyState::Idle);
                    shotThisAttack = false;
                }
            }
        }

        sprite.setTexture(*anim.textureFrames[currentFrame]);

        //if (currentState == EnemyState::Dying && !anim.loop &&
            //currentFrame >= static_cast<int>(anim.textureFrames.size()) - 1) {
            //isAlive = false;
            //std::cout << "[LeafBoss] Dying animation ended, boss is now dead\n";
        //}


        if (!shotThisAttack) {
            if (currentState == EnemyState::Attacking3 && currentFrame == 10) {
                createRainProjectiles(lastPlayerTargetPos);
                shotThisAttack = true;
				rainingActive = true; 
            }
            else if (currentState == EnemyState::Attacking1 && currentFrame == 1) {
                shootProjectile(currentAttack, lastPlayerTargetPos);
                shotThisAttack = true;
            }
            else if (currentState == EnemyState::Attacking2 && currentFrame == 7) {
                shootProjectile(currentAttack, lastPlayerTargetPos);
                shotThisAttack = true;
            }
            else if (currentState == EnemyState::Attacking4 && currentFrame == 4) {
                shootProjectile(currentAttack, lastPlayerTargetPos);
                shotThisAttack = true;
            }
            else if (currentState == EnemyState::Attacking5 && currentFrame == 1) {
                shootProjectile(currentAttack, lastPlayerTargetPos);
                shotThisAttack = true;
            }
        }
    }
}

int LeafBoss::getAttackDamage(LeafAttackType type) const {
    switch (type) {
    case LeafAttackType::Attack1:
        return 2;
    case LeafAttackType::Attack2_Poison:
        return 8;
    case LeafAttackType::Attack2_Entangle:
        return 9;
    case LeafAttackType::Attack3_Impact:
        return 5;
    case LeafAttackType::Attack4_Downward:
        return 15;
    case LeafAttackType::Attack5_Beam:
        return 20;
    default:
        return 0;
    }
}



void LeafBoss::setState(EnemyState newState) {
    if (currentState == newState) return; 
        currentState = newState;
        currentFrame = 0;
        animationTimer = 0.f;
    

    if (animations.count(currentState) > 0 && !animations[currentState].textureFrames.empty()) {
        sprite.setTexture(*animations[currentState].textureFrames[0]);
    }
}


void LeafBoss::draw(sf::RenderWindow& window) {
    if (!isAlive && currentState != EnemyState::Dying) return;

    Enemy::draw(window);

    for (auto& proj : projectiles) {
        proj.draw(window);
    }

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
    healthBar.setFillColor(sf::Color::Green);

    window.draw(border);
    window.draw(healthBar);
}


sf::FloatRect LeafBoss::getHitBox() const {
    return sprite.getGlobalBounds();
}

const std::vector<LeafProjectile>& LeafBoss::getProjectiles() const {
    return projectiles;
}

//bool LeafBoss::isAlive() const {
    //return isAlive;
//}

EnemyState LeafBoss::getCurrentState() const {
    return currentState;
}
