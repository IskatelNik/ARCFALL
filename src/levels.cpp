#include "levels.hpp"

Level makeLevel(int index) {
    Level level;
    level.ranges = {{
        {5, 80, 5},          // угол, градусы
        {0.1, 0.5, 0.025},   // растяжение, м
        {0.02, 0.08, 0.005}, // масса, кг
        {0, 4, 0.2},         // плотность, кг/м³
        {0, 20, 0.5},        // гравитация, м/с²
        {5, 80, 5}          // координата мишени, м
    }};
    if (index == 1) {
        level.name = L"Фиксированный угол";
        level.ranges[0] = {35, 35, 5};
        level.target.center = {50, 8};
    } else if (index == 2) {
        level.name = L"Ограниченное натяжение";
        level.shot.draw = 0.25;
        level.ranges[1].maximum = 0.25;
        level.target.center = {30, 10};
    } else if (index == 3) {
        level.name = L"Полигон";
        level.movableTarget = true;
        level.target.center = {50, 10};
    }
    // В заданиях положение мишени — часть условия, его менять нельзя.
    if (!level.movableTarget)
        level.ranges[5] = {level.target.center.x, level.target.center.x, 5};
    return level;
}
