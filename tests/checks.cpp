#include "game.hpp"
#include <algorithm>
#include <iostream>

int main() {
    int failures = 0;
    auto check = [&](const char* name, double error, double limit) {
        const bool passed = std::isfinite(error) && error <= limit;
        std::cout << name << ',' << error << ',' << limit << ',' << (passed ? "PASS" : "FAIL") << '\n';
        if (!passed) ++failures;
    };
    PhysicsSettings physics;
    ShotSettings shot;
    physics.density = 0;
    Arrow arrow = makeArrow({0, 1.5}, physics, shot);
    const Arrow initial = arrow;
    for (int i = 0; i < 2000; ++i) step(arrow, physics);
    const Vec2 expected = initial.position + initial.velocity * arrow.time +
        Vec2{0, -0.5 * physics.gravity * arrow.time * arrow.time};
    check("vacuum_position_error_m", (arrow.position - expected).length(), 0.011);
    check("vacuum_energy_relative_error", std::abs(energy(arrow, physics) / energy(initial, physics) - 1), 0.001);

    physics.gravity = 0;
    arrow = makeArrow({0, 1.5}, physics, shot);
    for (int i = 0; i < 1000; ++i) step(arrow, physics);
    check("free_motion_velocity_error", (arrow.velocity - initial.velocity).length(), 1e-10);
    check("free_motion_position_error", (arrow.position - initial.position - initial.velocity * arrow.time).length(), 1e-9);

    // В воздухе без тяжести энергия должна убывать на каждом шаге.
    physics.density = 4;
    physics.mass = 0.02;
    shot.draw = 0.5;
    arrow = makeArrow({0, 1.5}, physics, shot);
    double previousEnergy = energy(arrow, physics), maximumGrowth = 0;
    const double initialSpeed = arrow.velocity.length();
    for (int i = 0; i < 10000; ++i) {
        step(arrow, physics);
        const double current = energy(arrow, physics);
        if (!std::isfinite(current)) maximumGrowth = INFINITY;
        maximumGrowth = std::max(maximumGrowth, current - previousEnergy);
        previousEnergy = current;
    }
    check("drag_energy_growth_J", maximumGrowth, 1e-10);
    const double k = 0.5 * physics.density * dragArea / physics.mass;
    const double expectedSpeed = initialSpeed / (1 + k * initialSpeed * arrow.time);
    check("drag_speed_error_m_s", std::abs(arrow.velocity.length() - expectedSpeed), 0.01);

    check("fast_target_crossing", std::abs(segmentIntersection({0, 2}, {10, -2}, {4.9, 0}, {5.1, 0}) - 0.5), 1e-12);
    check("target_miss", std::abs(segmentIntersection({0, 2}, {10, -2}, {7, 0}, {8, 0}) + 1), 0);
    check("parallel_miss", std::abs(segmentIntersection({0, 1}, {10, 1}, {4, 0}, {6, 0}) + 1), 0);
    check("collinear_contact", std::abs(segmentIntersection({0, 0}, {10, 0}, {4, 0}, {6, 0}) - 0.4), 1e-12);
    check("endpoint_contact", std::abs(segmentIntersection({0, 1}, {2, -1}, {1, 0}, {2, 0}) - 0.5), 1e-12);
    check("stationary_miss", std::abs(segmentIntersection({0, 1}, {0, 1}, {4, 0}, {6, 0}) + 1), 0);

    physics = PhysicsSettings{};
    shot = ShotSettings{};
    auto landing = [&](double dt) -> double {
        Arrow flight = makeArrow({0, 1.5}, physics, shot);
        while (flight.time < maxFlightTime) {
            const Vec2 from = flight.position;
            step(flight, physics, dt);
            const double fraction = groundIntersection(from, flight.position);
            if (fraction >= 0) return (from + (flight.position - from) * fraction).x;
        }
        return INFINITY;
    };
    const double coarse = landing(1.0 / 500), normal = landing(physicsDt), fine = landing(1.0 / 2000);
    check("landing_step_difference_m", std::abs(normal - fine), 0.05);
    check("landing_error_ratio", std::abs(normal - fine) / std::abs(coarse - normal), 0.6);
    std::cout << "landing_x_m," << normal << '\n';

    Game game;
    game.physics = {0.04, 0, 0};
    game.reset();
    game.arrow.position = {0, 2};
    game.arrow.velocity = {2000, -2000};
    game.target.center = {1, 1};
    game.target.halfHeight = 0.1;
    game.singleStep();
    check("target_before_ground", game.result == ShotResult::Hit ? 0 : 1, 0);
    check("first_contact_position_m", (game.arrow.position - Vec2{1, 1}).length(), 1e-12);
    check("first_contact_time_s", std::abs(game.arrow.time - 0.0005), 1e-12);

    game = Game{};
    game.singleStep();
    const double mass = game.physics.mass;
    game.selected = 2;
    game.changeParameter(1);
    check("settings_locked_during_shot", std::abs(game.physics.mass - mass), 0);
    game.reset();
    game.changeParameter(1);
    check("settings_change_after_reset", std::abs(game.physics.mass - mass - 0.005), 1e-12);

    game.physics.mass = 0.02;
    game.physics.density = 4;
    game.physics.gravity = 0;
    game.shot = {80, 0.1};
    game.target.center = {80, 10};
    game.reset();
    game.togglePause();
    for (int i = 0; i < 610; ++i) game.update(0.1);
    check("zero_gravity_timeout", game.result == ShotResult::TimeLimit && !game.playing ? 0 : 1, 0);
    check("timeout_time_s", std::abs(game.arrow.time - maxFlightTime), 1e-8);
    check("final_sample_time_s", std::abs(game.samples.back().time - game.arrow.time), 0);

    game.selectLevel(1);
    game.aimAt(game.level.start + Vec2{10, 10});
    check("mouse_respects_fixed_angle", std::abs(game.shot.angle - 35), 0);
    game.selected = 0;
    game.changeParameter(1);
    check("level2_fixed_angle", std::abs(game.shot.angle - 35), 0);
    game.selected = 5;
    game.changeParameter(-1);
    game.moveTarget({10, 5});
    check("task_target_locked", (game.target.center - game.level.target.center).length(), 0);
    game.selectLevel(2);
    game.selected = 1;
    game.changeParameter(1);
    check("level3_draw_limit", std::abs(game.shot.draw - 0.25), 0);

    game.selectLevel(3);
    game.aimAt(game.level.start + Vec2{10, 10});
    check("mouse_aim_angle", std::abs(game.shot.angle - 45), 1e-12);
    game.aimAt(game.level.start + Vec2{0, 10});
    check("mouse_aim_limit", std::abs(game.shot.angle - 80), 0);
    game.moveTarget({40, 12});
    check("sandbox_target_move", (game.target.center - Vec2{40, 12}).length(), 0);
    game.moveTarget({100, -5});
    check("sandbox_target_bounds", (game.target.center - Vec2{80, 1}).length(), 0);
    game.singleStep();
    game.aimAt(game.level.start + Vec2{10, 10});
    check("mouse_aim_locked_during_flight", std::abs(game.shot.angle - 80), 0);
    game.moveTarget({30, 8});
    check("target_locked_during_flight", (game.target.center - Vec2{80, 1}).length(), 0);
    check("attempt_count_first_step", std::abs(game.attempts[3] - 1), 0);
    game.singleStep();
    check("attempt_count_not_per_step", std::abs(game.attempts[3] - 1), 0);
    game.reset();
    game.singleStep();
    check("attempt_count_retry", std::abs(game.attempts[3] - 2), 0);
    game.selectLevel(0);
    check("level_switch_clears_shot", game.arrow.time == 0 && !game.playing && game.result == ShotResult::None ? 0 : 1, 0);
    check("attempts_kept_after_switch", std::abs(game.attempts[3] - 2), 0);

    // В каждом задании должно существовать попадание с разрешённым растяжением.
    for (int level = 0; level < 3; ++level) {
        Game trial;
        trial.selectLevel(level);
        bool reached = false;
        const auto range = trial.level.ranges[1];
        for (double draw = range.minimum; draw <= range.maximum + 1e-9 && !reached; draw += range.increment) {
            trial.shot.draw = draw;
            trial.reset();
            trial.togglePause();
            for (int frame = 0; frame < 601 && trial.result == ShotResult::None; ++frame) trial.update(0.1);
            reached = trial.result == ShotResult::Hit;
        }
        check("level_reachable", reached ? 0 : 1, 0);
        check("level_completion", trial.completed[level] ? 0 : 1, 0);
        trial.nextLevel();
        check("next_level", std::abs(trial.levelIndex - level - 1), 0);
    }
    Game miss;
    miss.physics = {0.04, 0, 0};
    miss.reset();
    miss.arrow.velocity = {2000, 0};
    miss.target.center = {1, 10};
    miss.singleStep();
    check("flight_continues_past_target", miss.result == ShotResult::None && miss.arrow.position.x > 1 ? 0 : 1, 0);
    miss.physics.gravity = 9.81;
    miss.togglePause();
    for (int i = 0; i < 100 && miss.result == ShotResult::None; ++i) miss.update(0.1);
    check("miss_finishes_at_ground", miss.result == ShotResult::Miss ? 0 : 1, 0);
    check("miss_ground_height", std::abs(miss.arrow.position.y), 1e-12);
    check("miss_does_not_complete", miss.completed[0] ? 1 : 0, 0);
    Game peak;
    peak.target.center = {1, 25};
    peak.togglePause();
    for (int i = 0; i < 100 && peak.playing; ++i) peak.update(0.1);
    check("peak_retained_after_landing", peak.maxHeight > 10 && peak.arrow.position.y < 0.001 ? 0 : 1, 0);
    peak.reset();
    check("peak_reset", std::abs(peak.maxHeight - peak.level.start.y), 0);
    return failures == 0 ? 0 : 1;
}
