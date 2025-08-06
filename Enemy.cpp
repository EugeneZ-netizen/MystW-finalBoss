#include "Enemy.h"
#include <iostream> // For debugging

// Constructor
Enemy::Enemy(float startX, float startY, int initialHealth, float enemySpeed)
    : position(startX, startY),
    health(initialHealth),
    maxHealth(initialHealth),
    speed(enemySpeed),
    currentState(EnemyState::Idle),
    currentFrame(0),
    animationTimer(0.f),
    direction(1.0f),
    isAlive(true),
    isHurting(false),
    hurtDuration(0.7f) // Default hurt duration, can be overridden
{
    sprite.setPosition(position);
    // Derived class will call loadSpecificAssets() and then likely setState(EnemyState::Idle)
}

void Enemy::update(float deltaTime, const sf::Vector2f& playerPos, const sf::FloatRect& playerHitBox) {


    // Dying state handling
    if (currentState == EnemyState::Dying) {
        animate(deltaTime);

        const Animation& anim = animations[currentState];
        std::cout << "[Enemy Dying] Frame: " << currentFrame
            << " / " << anim.textureFrames.size()
            << ", Loop: " << anim.loop << "\n";

        if (!anim.textureFrames.empty() && !anim.loop &&
            currentFrame >= static_cast<int>(anim.textureFrames.size()) - 1) {
            isAlive = false;
            std::cout << "[Enemy Dying] Animation finished. Marking dead.\n";
        }

        return;
    }

    if (!isAlive) {
        return;
    }
    std::cout << "[Enemy Update] Alive: " << isAlive << ", state = " << static_cast<int>(currentState) << "\n";
    // Hurting state handling
    if (isHurting) {
        animate(deltaTime);
        if (hurtTimer.getElapsedTime().asSeconds() > hurtDuration) {
            isHurting = false;
            if (isAlive) { // Only go to idle if still alive
                setState(EnemyState::Idle);
            }
        }
        return; // No other logic if hurting
    }

    // Let derived class handle specific AI (movement, attacking decisions)
    updateAI(deltaTime, playerPos, playerHitBox);

    // Update sprite position based on internal position
    sprite.setPosition(position);
    // Animate current state (Idle, Running, Attacking)
    animate(deltaTime);
}

//void Enemy::draw(sf::RenderWindow& window) {
    //if (!isAlive && currentState != EnemyState::Dying) { // Don't draw if dead, unless it's the dying animation itself
        //return;
    //}
    //if (currentState == EnemyState::Dying && !animations[EnemyState::Dying].frames.empty() && currentFrame >= static_cast<int>(animations[EnemyState::Dying].frames.size()) - 1) {
        // If dying animation is finished, and isAlive is already set to false, don't draw.
        //if (!isAlive) return;
    //}
    //window.draw(sprite);
//}

void Enemy::draw(sf::RenderWindow& window) {
    if (!isAlive && currentState != EnemyState::Dying) return;


    if (currentState == EnemyState::Dying && animations.count(EnemyState::Dying) > 0) {
        const auto& dyingAnim = animations.at(EnemyState::Dying);
        if (!dyingAnim.frames.empty() && currentFrame >= static_cast<int>(dyingAnim.frames.size()) - 1 && !isAlive) {
            return;
        }
        std::cout << "[DEBUG] Drawing Dying animation frame: " << currentFrame << "\n";
    }

    window.draw(sprite);
}


void Enemy::takeDamage(int damageAmount) {
    std::cout << "[DEBUG] Enemy::takeDamage called\n";

    if (!isAlive || isHurting || currentState == EnemyState::Dying) {
        std::cout << "[BLOCKED] Cannot take damage (Alive: " << isAlive
            << ", Hurting: " << isHurting
            << ", State: " << static_cast<int>(currentState) << ")\n";
        return;
    }

    health -= damageAmount;
    std::cout << "[HIT] Damage: " << damageAmount << ", New Health: " << health << "\n";

    isHurting = true;
    hurtTimer.restart();

    if (health <= 0) {
        health = 0;
        isAlive = false;
        setState(EnemyState::Dying);
        std::cout << "[DIE] Enemy is dying\n";
    }
    else {
        setState(EnemyState::Hurt);
    }
}


void Enemy::animate(float dt) {
    if (animations.find(currentState) == animations.end()) return;
    const Animation& anim = animations[currentState];
    if ((anim.type == AnimationType::TextureSheet && anim.frames.empty()) ||
        (anim.type == AnimationType::TextureList && anim.textureFrames.empty())) return;

    animationTimer += dt;

    if (animationTimer >= anim.frameDuration) {
        animationTimer -= anim.frameDuration;
        currentFrame++;

        if (anim.loop)
            currentFrame %= (anim.type == AnimationType::TextureList ? anim.textureFrames.size() : anim.frames.size());
        else if (currentFrame >= (anim.type == AnimationType::TextureList ? anim.textureFrames.size() : anim.frames.size()))
            currentFrame = (anim.type == AnimationType::TextureList ? anim.textureFrames.size() : anim.frames.size()) - 1;
    }

    if (anim.type == AnimationType::TextureSheet) {
        sprite.setTexture(*anim.sheet);
        sprite.setTextureRect(anim.frames[currentFrame]);
    }
    else if (anim.type == AnimationType::TextureList) {
        sprite.setTexture(*anim.textureFrames[currentFrame], true);
    }
}


void Enemy::setState(EnemyState newState) {
    if (currentState != newState || (newState == EnemyState::Hurt && !isHurting) || (newState == EnemyState::Attacking1 && currentState != EnemyState::Attacking1)) {
        // Allow re-triggering attack/hurt if not already in it
        currentState = newState;
        currentFrame = 0;
        animationTimer = 0.f;

        if (animations.count(currentState) && !animations[currentState].frames.empty()) {
            sprite.setTexture(*animations[currentState].sheet); // Ensure correct sheet is set
            sprite.setTextureRect(animations[currentState].frames[0]);
            adjustSpriteOriginAndScale(); // Adjust origin for new frame size potentially
        }
        else {
            // std::cerr << "Warning: No animation frames for state " << static_cast<int>(newState) << std::endl;
        }
    }

    if (newState == EnemyState::Dying)
        std::cout << "[DEBUG] LeafBoss setState: Dying\n";

}

void Enemy::updateFacingDirection(const sf::Vector2f& playerPos) {
    if (playerPos.x < position.x) {
        direction = -1.0f; // Player is to the left
    }
    else {
        direction = 1.0f; // Player is to the right
    }
    adjustSpriteOriginAndScale();
}

void Enemy::adjustSpriteOriginAndScale() {
    // This might need to be more sophisticated if frame sizes vary wildly
    // For now, assuming a consistent desired visual scale.
    // Derived classes might override this if their sprites need special handling.
    sf::FloatRect localBounds = sprite.getLocalBounds(); // Use local bounds for origin
    sprite.setOrigin(localBounds.width / 2.0f, localBounds.height); // Example: origin at bottom-center
    sprite.setScale(direction * 4.0f, 4.0f); // Use the general scale from your old code
}


//bool Enemy::isDead() const {
    //return !isAlive && currentState == EnemyState::Dying && currentFrame >= static_cast<int>(animations.at(EnemyState::Dying).frames.size()) - 1;
    // A more robust check for "completely finished dying and can be removed"
    // The main loop can also just check `!isAlive` after `update` and if the dying animation is visually over.
    // For removal from vector, `!isAlive` after its final animation frame is key.
//}

bool Enemy::isDead() const {
    if (currentState == EnemyState::Dying) {
        const auto it = animations.find(EnemyState::Dying);
        if (it != animations.end() && !it->second.loop) {
            int frameCount = it->second.textureFrames.size();
            return currentFrame >= frameCount - 1;
        }
    }
    return false;
}

sf::Vector2f Enemy::getPosition() const {
    return position;
}

sf::FloatRect Enemy::getBounds() const {
    return sprite.getGlobalBounds();
}

sf::FloatRect Enemy::getHitBox() const {
    // Generic hitbox calculation, can be overridden by derived classes if needed
    sf::FloatRect box = sprite.getGlobalBounds();
    float shrinkHorizontal = 0.6f; // Make hitbox 60% of sprite width
    float shrinkVertical = 0.6f;   // Make hitbox 60% of sprite height

    box.left += box.width * (1.0f - shrinkHorizontal) / 2.0f;
    box.width *= shrinkHorizontal;
    box.top += box.height * (1.0f - shrinkVertical) / 2.0f;
    box.height *= shrinkVertical;
    return box;
}

bool Enemy::checkIsHurting() const {
    return isHurting;
}