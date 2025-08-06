#include "LeafProjectile.h"
#include "LeafAttackType.h" 
#include <iostream>

LeafProjectile::LeafProjectile(
    const std::vector<std::shared_ptr<sf::Texture>>& frames,
    const sf::Vector2f& spawnPos,
    const sf::Vector2f& velocity,
    float frameDuration,
    LeafAttackType type)
    : frames(frames), velocity(velocity), frameDuration(frameDuration),
    currentFrame(0), elapsedTime(0.f), type(type), state(ProjectileState::Flying),
    alive(true), hitPlayer(false), hasTargetY(false), targetY(0.f),
    impactFrame(0), impactTimer(0.f), timeSinceImpact(0.f)
{
    if (!frames.empty()) {
        sprite.setTexture(*frames[0]);

        sf::FloatRect bounds = sprite.getLocalBounds();

        if (type == LeafAttackType::Attack2_Poison || type == LeafAttackType::Attack2_Entangle || type == LeafAttackType::Attack5_Beam) {
            sprite.setOrigin(0.f, bounds.height / 2.f);
        }
        else {
            sprite.setOrigin(bounds.width / 2.f, bounds.height / 2.f);
        }

        switch (type) {
        case LeafAttackType::Attack2_Poison:
        case LeafAttackType::Attack2_Entangle:
            sprite.setScale(3.f, 3.f);
            break;
        case LeafAttackType::Attack3_Rain:
            sprite.setScale(3.0f, 3.0f);
            break;
        case LeafAttackType::Attack3_Impact:
            sprite.setScale(3.5f, 3.5f);
            break;
        case LeafAttackType::Attack4_Downward:
            sprite.setScale(2.5f, 2.5f);
            break;
        case LeafAttackType::Attack5_Beam:
            sprite.setScale(2.2f, 2.2f);
            break;
        default:
            sprite.setScale(3.5f, 3.5f);
            break;
        }
    }

    sprite.setPosition(spawnPos);

    if (velocity.x < 0) {
        sprite.setScale(-std::abs(sprite.getScale().x), sprite.getScale().y);
    }
    else {
        sprite.setScale(std::abs(sprite.getScale().x), sprite.getScale().y);
    }
}

void LeafProjectile::update(float deltaTime) {
    elapsedTime += deltaTime;

    if (!frames.empty() && elapsedTime >= frameDuration) {
        elapsedTime = 0.f;
        currentFrame++;

        if (type == LeafAttackType::Attack4_Downward && hitPlayer) {
            if (currentFrame >= static_cast<int>(frames.size())) {
                alive = false;
                return;
            }
        }
        else {
            currentFrame %= frames.size();
        }

        sprite.setTexture(*frames[currentFrame]);
    }

    sprite.move(velocity * deltaTime);

    float yNow = sprite.getPosition().y;
    float diff = yNow - targetY;

    if (hasTargetY && state == ProjectileState::Flying && std::abs(diff) <= 50.f) {
        if (type == LeafAttackType::Attack4_Arrow) {
            alive = false;
            triggerDownwardAt = sprite.getPosition();
            triggeredDownward = true;
            return;
        }

        if (!impactFrames.empty()) {
            state = ProjectileState::Impacting;
            sprite.setTexture(*impactFrames[0]);
            sprite.setPosition(sprite.getPosition().x, targetY);
            velocity = { 0.f, 0.f };
            impactFrame = 0;
            impactTimer = 0.f;
        }
        else {
            if (type == LeafAttackType::Attack4_Downward) {
                state = ProjectileState::Idle;
                velocity = { 0.f, 0.f };
                timeSinceImpact = 0.f;
            }
            else {
                alive = false;
            }
        }
    }

    if (type == LeafAttackType::Attack4_Downward && state == ProjectileState::Idle) {
        timeSinceImpact += deltaTime;

        if (timeSinceImpact > 5.f) {
            alive = false;
        }
    }

    if (state == ProjectileState::Impacting) {
        impactTimer += deltaTime;
        if (impactTimer >= frameDuration) {
            impactTimer = 0.f;
            impactFrame++;
            if (impactFrame < static_cast<int>(impactFrames.size())) {
                sprite.setTexture(*impactFrames[impactFrame]);
            }
            else {
                alive = false;
            }
        }
    }
}

bool LeafProjectile::isFinished() const {
    return !alive;
}

void LeafProjectile::draw(sf::RenderWindow& window) const {
    window.draw(sprite);
}

sf::FloatRect LeafProjectile::getBounds() const {
    return sprite.getGlobalBounds();
}

sf::FloatRect LeafProjectile::getHitBox() const {
    sf::FloatRect box = sprite.getGlobalBounds();
    float shrink = 0.4f;
    box.left += box.width * shrink / 2.f;
    box.top += box.height * shrink / 2.f;
    box.width *= (1.f - shrink);
    box.height *= (1.f - shrink);
    return box;
}

bool LeafProjectile::hasHitPlayer() const {
    return hitPlayer;
}

void LeafProjectile::setHitPlayer(bool hit) {
    hitPlayer = hit;
}
