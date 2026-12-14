#include "game.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <numbers>

Game::Game() { reset(); }

void Game::selectLevel(int index) {
    levelIndex = std::clamp(index, 0, levelCount - 1);
    level = makeLevel(levelIndex);
    physics = level.physics;
    shot = level.shot;
    target = level.target;
    selected = 0;
    slow = false;
    reset();
}

void Game::nextLevel() {
    if (completed[levelIndex] && levelIndex < levelCount - 1) selectLevel(levelIndex + 1);
}

bool Game::canEdit() const {
    return !playing && (arrow.time == 0 || result != ShotResult::None);
}

void Game::moveTarget(Vec2 position) {
    if (!level.movableTarget) { message = L"Мишень задана уровнем"; return; }
    if (!canEdit()) { message = L"Сначала R — новый выстрел"; return; }
    target.center = {std::clamp(position.x, sandboxMinX, sandboxMaxX),
        std::clamp(position.y, target.halfHeight, sandboxMaxY)};
    reset();
}

void Game::aimAt(Vec2 position) {
    if (!canEdit()) { message = L"Сначала R — новый выстрел"; return; }
    const auto& range = level.ranges[0];
    if (range.minimum == range.maximum) { message = L"Угол задан уровнем"; return; }
    const Vec2 direction = position - level.start;
    if (direction.length() < 1e-9) return;
    shot.angle = std::clamp(std::atan2(direction.y, direction.x) * 180 / std::numbers::pi,
        range.minimum, range.maximum);
    reset();
}

void Game::recordSample() {
    samples.push_back({arrow.time, arrow.position.x, arrow.position.y,
        arrow.velocity.length(), energy(arrow, physics)});
}

void Game::reset() {
    arrow = makeArrow(level.start, physics, shot);
    maxHeight = arrow.position.y;
    result = ShotResult::None;
    playing = false;
    accumulator = 0;
    nextSample = sampleInterval;
    message.clear();
    samples.clear();
    recordSample();
}

void Game::togglePause() {
    if (result == ShotResult::None) playing = !playing;
}

std::array<double, controlCount> Game::parameterValues() const {
    return {shot.angle, shot.draw, physics.mass, physics.density, physics.gravity, target.center.x};
}

void Game::changeParameter(int direction) {
    setParameter(parameterValues()[selected] + direction * level.ranges[selected].increment);
}

void Game::setParameter(double value) {
    if (!canEdit()) {
        message = L"Сначала R — новый выстрел";
        return;
    }
    const auto& range = level.ranges[selected];
    if (range.minimum == range.maximum) { message = L"Параметр задан уровнем"; return; }
    value = std::clamp(value, range.minimum, range.maximum);
    if (value == parameterValues()[selected]) { message.clear(); return; }
    switch (selected) {
        case 0: shot.angle = value; break;
        case 1: shot.draw = value; break;
        case 2: physics.mass = value; break;
        case 3: physics.density = value; break;
        case 4: physics.gravity = value; break;
        case 5: target.center.x = value; break;
    }
    reset();
}

void Game::advance(double duration) {
    accumulator += duration;
    while (accumulator >= physicsDt && result == ShotResult::None) {
        if (arrow.time == 0) ++attempts[levelIndex];
        const Arrow previous = arrow;
        const double dt = std::min(physicsDt, maxFlightTime - arrow.time);
        step(arrow, physics, dt);
        accumulator -= physicsDt;

        const double ground = groundIntersection(previous.position, arrow.position);
        const double contact = segmentIntersection(previous.position, arrow.position,
            target.center - Vec2{0, target.halfHeight}, target.center + Vec2{0, target.halfHeight});
        double fraction = -1;
        if (contact >= 0 && (ground < 0 || contact <= ground)) {
            fraction = contact;
            result = ShotResult::Hit;
        } else if (ground >= 0) {
            fraction = ground;
            result = ShotResult::Miss;
        }
        if (fraction >= 0) {
            // Сохраняем именно первое касание, а не конец шага за мишенью.
            arrow.position = previous.position + (arrow.position - previous.position) * fraction;
            arrow.velocity = previous.velocity + (arrow.velocity - previous.velocity) * fraction;
            arrow.time = previous.time + dt * fraction;
        } else if (arrow.time >= maxFlightTime - 1e-9) {
            result = ShotResult::TimeLimit;
        }
        maxHeight = std::max(maxHeight, arrow.position.y);
        if (arrow.time >= nextSample || result != ShotResult::None) {
            recordSample();
            nextSample += sampleInterval;
        }
    }
    if (result != ShotResult::None) {
        playing = false;
        accumulator = 0;
        if (result == ShotResult::Hit && !level.movableTarget) completed[levelIndex] = true;
    }
}

void Game::update(double elapsed) {
    if (playing) advance(std::clamp(elapsed, 0.0, 0.1) * (slow ? 0.1 : 1));
}

void Game::singleStep() {
    if (!playing && result == ShotResult::None) advance(1.0 / 60);
}

void Game::saveCsv() {
    std::error_code error;
    std::filesystem::create_directories("results", error);
    if (error) { message = L"Нет доступа к папке results"; return; }
    // Новое имя не перезаписывает измерения старой упругой модели.
    std::ofstream file("results/point_shot.csv");
    file << std::setprecision(12);
    file << "# model=point,level=" << levelIndex + 1 << ",attempt=" << attempts[levelIndex]
         << ",angle=" << shot.angle << ",draw=" << shot.draw << ",mass=" << physics.mass
         << ",density=" << physics.density << ",gravity=" << physics.gravity
         << ",target_x=" << target.center.x << ",target_y=" << target.center.y
         << ",target_half_height=" << target.halfHeight << ",dt=" << physicsDt << '\n';
    file << "time_s,x_m,y_m,speed_m_s,energy_J\n";
    for (const auto& point : samples)
        file << point.time << ',' << point.x << ',' << point.y << ',' << point.speed << ',' << point.energy << '\n';
    file.flush();
    message = file ? L"CSV сохранён в results" : L"Ошибка сохранения CSV";
}
