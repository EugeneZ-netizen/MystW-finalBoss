#pragma once

enum class EnemyState {
    Idle,
    Walk,
    Hurt,
    Die,

    // ? Thêm các tr?ng thái t?n công riêng cho Boss
    Attacking1,  // Melee
    Attacking2,  // Horizontal projectile
    Attacking3,  // Rain
    Attacking4,  // Downward
    Attacking5   // Beam
};

