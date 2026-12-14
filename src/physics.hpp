#pragma once
#include <cmath>

constexpr double physicsDt = 1.0 / 1000; // с, не зависит от частоты кадров
constexpr double bowStiffness = 600;     // Н/м
constexpr double bowEfficiency = 0.8;
constexpr double dragArea = 0.0006;      // Cd * A, м²

struct Vec2 {
    double x = 0, y = 0;
    Vec2 operator+(Vec2 b) const { return {x + b.x, y + b.y}; }
    Vec2 operator-(Vec2 b) const { return {x - b.x, y - b.y}; }
    Vec2 operator*(double k) const { return {x * k, y * k}; }
    double dot(Vec2 b) const { return x * b.x + y * b.y; }
    double length() const { return std::hypot(x, y); }
    Vec2 perpendicular() const { return {-y, x}; }
};

struct PhysicsSettings {
    double mass = 0.04;    // кг, положительная
    double density = 1.2;  // кг/м³, неотрицательная
    double gravity = 9.81; // м/с², направлена вниз
};

struct ShotSettings {
    double angle = 35; // градусы над горизонтом
    double draw = 0.3; // растяжение тетивы, м
};

struct Arrow {
    Vec2 position, velocity;
    double time = 0;
};

double launchSpeed(const PhysicsSettings& physics, const ShotSettings& shot);
Arrow makeArrow(Vec2 start, const PhysicsSettings& physics, const ShotSettings& shot);
void step(Arrow& arrow, const PhysicsSettings& physics, double dt = physicsDt);
double energy(const Arrow& arrow, const PhysicsSettings& physics);

// Доля пути от from до to в месте пересечения; -1, если пересечения нет.
double segmentIntersection(Vec2 from, Vec2 to, Vec2 a, Vec2 b);
double groundIntersection(Vec2 from, Vec2 to);
