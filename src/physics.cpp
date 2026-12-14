#include "physics.hpp"
#include <algorithm>
#include <numbers>

double launchSpeed(const PhysicsSettings& physics, const ShotSettings& shot) {
    return std::sqrt(bowEfficiency * bowStiffness * shot.draw * shot.draw / physics.mass);
}

Arrow makeArrow(Vec2 start, const PhysicsSettings& physics, const ShotSettings& shot) {
    const double angle = shot.angle * std::numbers::pi / 180;
    return {start, Vec2{std::cos(angle), std::sin(angle)} * launchSpeed(physics, shot), 0};
}

void step(Arrow& arrow, const PhysicsSettings& physics, double dt) {
    // Воздух неподвижен: F = -rho * CdA * |v| * v / 2.
    const Vec2 drag = arrow.velocity * (-0.5 * physics.density * dragArea * arrow.velocity.length());
    const Vec2 acceleration = Vec2{0, -physics.gravity} + drag * (1.0 / physics.mass);
    // Полуявный Эйлер: сначала скорость, затем положение.
    arrow.velocity = arrow.velocity + acceleration * dt;
    arrow.position = arrow.position + arrow.velocity * dt;
    arrow.time += dt;
}

double energy(const Arrow& arrow, const PhysicsSettings& physics) {
    return 0.5 * physics.mass * arrow.velocity.dot(arrow.velocity) +
        physics.mass * physics.gravity * arrow.position.y;
}

static double cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }

double segmentIntersection(Vec2 from, Vec2 to, Vec2 a, Vec2 b) {
    constexpr double epsilon = 1e-12;
    const Vec2 movement = to - from, edge = b - a;
    const double denominator = cross(movement, edge);
    if (std::abs(denominator) < epsilon) {
        // Параллельные отрезки: касание возможно только на одной прямой.
        if (std::abs(cross(a - from, movement)) > epsilon) return -1;
        const double lengthSquared = movement.dot(movement);
        if (lengthSquared < epsilon) {
            if (std::abs(cross(from - a, edge)) > epsilon) return -1;
            return (from - a).dot(from - b) <= epsilon ? 0 : -1;
        }
        const double first = (a - from).dot(movement) / lengthSquared;
        const double second = (b - from).dot(movement) / lengthSquared;
        const double entry = std::max(0.0, std::min(first, second));
        const double exit = std::min(1.0, std::max(first, second));
        return entry <= exit ? entry : -1;
    }
    const double alongPath = cross(a - from, edge) / denominator;
    const double alongEdge = cross(a - from, movement) / denominator;
    if (alongPath < -epsilon || alongPath > 1 + epsilon ||
        alongEdge < -epsilon || alongEdge > 1 + epsilon) return -1;
    return std::clamp(alongPath, 0.0, 1.0);
}

double groundIntersection(Vec2 from, Vec2 to) {
    if (from.y <= 0) return 0;
    if (to.y > 0) return -1;
    return from.y / (from.y - to.y);
}
