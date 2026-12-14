#pragma once
#include "levels.hpp"
#include <string>
#include <vector>

constexpr double maxFlightTime = 60; // Ограничение ожидания, в том числе при g = 0.
constexpr double sampleInterval = 1.0 / 120;

enum class ShotResult { None, Hit, Miss, TimeLimit };
struct Sample { double time, x, y, speed, energy; };

struct Game {
    Level level = makeLevel(0);
    PhysicsSettings physics = level.physics;
    ShotSettings shot = level.shot;
    Target target = level.target;
    Arrow arrow;
    double maxHeight = 0;
    std::vector<Sample> samples;
    ShotResult result = ShotResult::None;
    bool playing = false, slow = false;
    int selected = 0;
    int levelIndex = 0;
    std::array<int, levelCount> attempts{};
    std::array<bool, levelCount> completed{};
    std::wstring message;

    Game();
    void reset();
    void selectLevel(int index);
    void nextLevel();
    bool canEdit() const;
    void moveTarget(Vec2 position);
    void aimAt(Vec2 position);
    void togglePause();
    void setParameter(double value);
    void changeParameter(int direction);
    std::array<double, controlCount> parameterValues() const;
    void update(double elapsed);
    void singleStep();
    void saveCsv();

private:
    double accumulator = 0, nextSample = sampleInterval;
    void advance(double duration);
    void recordSample();
};
