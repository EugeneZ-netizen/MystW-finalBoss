#pragma once

// Các lo?i ?òn t?n công mà LeafBoss có th? s? d?ng
enum class LeafAttackType {
    None = 0,              // M?c ??nh không có
    Attack1,               // T?n công c?n chi?n
    Attack2_Poison,        // B?n m?i tên ??c
    Attack2_Entangle,      // B?n m?i tên trói
    Attack3_Rain,          // M?i tên r?i t? trên tr?i
    Attack3_Impact,        // Hi?u ?ng cây m?c sau khi Rain ch?m ??t
    Attack4_Downward,  
	Attack4_Diagonal,
    Attack4_Arrow,
    Attack5_Beam         
};
