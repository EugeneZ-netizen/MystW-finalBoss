#include <iostream>
#include "Player.h"
#include "Spirit.h"
#include "Elf.h"    // Include Elf.h (which includes the new base Enemy.h)
#include "Striker.h"
#include "LeafBoss.h"
#include "WaterBoss.h"

int main()
{
    // ... (window, player, spirit initialization) ...
    //---------- INITIALIZE ----------
    sf::ContextSettings settings;
    settings.antialiasingLevel = 8; // Enable anti-aliasing for smoother edges

	// Get the desktop resolution
    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    unsigned int realWidth = desktop.width;
    unsigned int realHeight = desktop.height;

    std::cout << "Desktop resolution: " << realWidth << " x " << realHeight << "\n";
	// Create a fullscreen window with the desktop resolution
    sf::RenderWindow window(sf::VideoMode(realWidth, realHeight), "Game", sf::Style::Default);
    sf::View view(sf::FloatRect(0, 0, 1920, 1080)); // logic size
    window.setView(view);

    //---------- INITIALIZE ----------

    Player player;
    player.Initialize(); // Initialize the player
    player.Load();

    Spirit spirit;
    spirit.loadAssets();

    sf::Clock clock;
    sf::Clock frameClock;
    const float targetFrameTime = 1.f / 60.f; // 60 FPS

    std::vector<std::unique_ptr<Enemy>> enemies; // This remains the same! Polymorphism at work.

	// Create enemies using polymorphism
	// Base folder, X, Y coordinates
    //enemies.emplace_back(std::make_unique<Elf>("Assets/Enemy/Elf/Textures", 2000.0f, 800.0f));
    //enemies.emplace_back(std::make_unique<Elf>("Assets/Enemy/Elf/Textures", 2200.0f, 800.0f));
	//enemies.emplace_back(std::make_unique<Striker>("Assets/Enemy/Striker/Textures", -100.0f, 880.0f));
    enemies.emplace_back(std::make_unique<LeafBoss>("Assets/Enemy/LeafBoss", 200.0f, 800.0f));
    enemies.emplace_back(std::make_unique<WaterBoss>("Assets/Enemy/WaterBoss", 800.0f, 800.0f));
    std::cout << "[DEBUG] LeafBoss created\n";

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
            // Optionally handle other events (resize window, key, etc.)
        }
        
        float deltaTime = clock.restart().asSeconds();

        // --- EXAMPLE OF ACTIVATING THE SPIRIT ---
        // This logic would be tied to a real game event, like picking up an item.
        // For testing, we can use a key press.
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::G) && !spirit.isActive()) {
            spirit.activate();
        }

        player.Update(deltaTime);

        // The spirit's update logic is now self-contained.
        // It will do nothing if it's not active.
        spirit.update(deltaTime, player.getPosition(), enemies);

        for (auto it = enemies.begin(); it != enemies.end(); ) {
            Enemy* currentEnemy = it->get();

            if (LeafBoss* boss = dynamic_cast<LeafBoss*>(currentEnemy)) {
                // Gọi hàm overload có Player&
                boss->update(deltaTime, player.getPosition(), player.getHitBox(), player);
            }
            else {
                // Các enemy khác dùng update mặc định
                currentEnemy->update(deltaTime, player.getPosition(), player.getHitBox());
            }


            if (currentEnemy->isDead()) { // isDead() should mean "animation finished and can be removed"
                it = enemies.erase(it);
                std::cout << "Enemy removed from game." << std::endl;
            }
            else {
                // Player attacks enemy
                if (player.isAttacking && !player.attackRegistered && !currentEnemy->checkIsHurting() && player.getAttackBounds().intersects(currentEnemy->getHitBox())) {
                    currentEnemy->takeDamage(20); // Example damage amount
                    player.attackRegistered = true;
                    std::cout << "Player attacked enemy!" << std::endl;
                    // Death check after player attack is implicitly handled by enemy's own update/isDead next iteration
                }

                // Enemy (specifically Elf) arrows hit player
                // This needs to be type-checked or handled via a virtual method in Enemy
                // Option 1: Dynamic cast (safer)
                if (Elf* elf = dynamic_cast<Elf*>(currentEnemy)) {
                    if (elf->checkArrowCollisions(player.getHitBox())) {
                        player.takeDamage(5);
                        elf->removeArrowsCollidingWith(player.getHitBox());
                        std::cout << "Player hit by Elf arrow!" << std::endl;
                    }
                }

 
                if (LeafBoss* boss = dynamic_cast<LeafBoss*>(currentEnemy)) {
                    for (const auto& proj : boss->getProjectiles()) {
                        if (proj.getHitBox().intersects(player.getHitBox())) {
                            int damage;
                            switch (proj.getType()) {
                            case LeafAttackType::Attack1:             damage = 10; break;
                            case LeafAttackType::Attack2_Poison:      damage = 8;  break;
                            case LeafAttackType::Attack2_Entangle:    damage = 6;  break;
                            case LeafAttackType::Attack3_Impact:      damage = 5; break;
                            case LeafAttackType::Attack3_Rain:      damage = 5; break;
                            case LeafAttackType::Attack4_Downward:    damage = 15; break;
                            case LeafAttackType::Attack5_Beam:        damage = 0; break;
                            default:                                  damage = 0;  break;
                            }

                            if (damage > 0) {
                                player.takeDamage(damage);
                                std::cout << "[HIT] Player hit by LeafBoss attack! Damage = " << damage << "\n";
                            }
                        }
                    }
                }

                if (WaterBoss* water = dynamic_cast<WaterBoss*>(currentEnemy)) {
                    EnemyState state = water->getCurrentState();

                    if (state == EnemyState::Attacking1 && water->getHitBox().intersects(player.getHitBox())) {
                        player.takeDamage(6);
                        std::cout << "[HIT] Player hit by WaterBoss Attack1! Damage = 8\n";
                    }
                    else if (state == EnemyState::Attacking2 && water->getHitBox().intersects(player.getHitBox())) {
                        player.takeDamage(8);
                        std::cout << "[HIT] Player hit by WaterBoss Attack2! Damage = 10\n";
                    }
                    else if (state == EnemyState::Attacking3 && water->getHitBox().intersects(player.getHitBox())) {
                        player.takeDamage(9);
                        std::cout << "[HIT] Player hit by WaterBoss Attack3! Damage = 12\n";
                    }
                    else if (state == EnemyState::Attacking4 && water->getHitBox().intersects(player.getHitBox())) {
                        player.takeDamage(7); // Đây là cú đánh trên đỉnh khi nhảy
                        std::cout << "[HIT] Player hit by WaterBoss Jump Attack4! Damage = 18\n";
                    }
                    else if (state == EnemyState::Attacking5 && water->getHitBox().intersects(player.getHitBox())) {
                        player.takeDamage(15);
                        std::cout << "[HIT] Player hit by WaterBoss Attack5! Damage = 20\n";
                    }
                }
                
                if (Striker* striker = dynamic_cast<Striker*>(currentEnemy)) {
                    if (striker->attackRegistered) {
                        player.takeDamage(5);
                        std::cout << "Player hit by Striker!" << std::endl;
                    }
				}
                // Option 2: Add virtual checkProjectileCollisions to base Enemy (better for many enemy types)
                // In Enemy.h: virtual bool checkProjectileCollisions(const sf::FloatRect& playerBounds) { return false; }
                //             virtual void handleProjectileCollisions(const sf::FloatRect& playerBounds) {}
                // In Elf.h: override these to use its arrow logic.
                // Then in main:
                // if (currentEnemy->checkProjectileCollisions(player.getHitBox())) {
                //     player.takeDamage(5); // Damage might need to be enemy-specific
                //     currentEnemy->handleProjectileCollisions(player.getHitBox());
                // }

                ++it;
            }
        }

        window.clear(sf::Color::Black);
        window.draw(player.sprite);
        for (const auto& enemy : enemies) {
            enemy->draw(window);
        }
        spirit.draw(window); // Draw the spirit if active
        window.display();

        // Cap frame rate
        //float elapsed = frameClock.getElapsedTime().asSeconds();
        //if (elapsed < targetFrameTime)
            //sf::sleep(sf::seconds(targetFrameTime - elapsed));
        //frameClock.restart();
    }
    return 0;

}