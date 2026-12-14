#pragma once
#include "physics.hpp"
#include <array>

// Первые пять строк — физические параметры, шестая — положение мишени.
constexpr int controlCount = 6;
constexpr int levelCount = 4;
constexpr double sandboxMinX = 5, sandboxMaxX = 80, sandboxMaxY = 30;
struct ParameterRange { double minimum, maximum, increment; };

struct Target {
    Vec2 center{30, 15};
    double halfHeight = 1; // Вертикальная мишень высотой 2 м.
};

struct Level {
    const wchar_t* name = L"Знакомство";
    Vec2 start{0, 1.5};
    PhysicsSettings physics;
    ShotSettings shot;
    Target target;
    std::array<ParameterRange, controlCount> ranges;
    bool movableTarget = false;
};

// Индексы 0..3 соответствуют F1..F4.
Level makeLevel(int index);
