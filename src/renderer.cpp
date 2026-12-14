#include "renderer.hpp"
#include <algorithm>
#include <iomanip>
#include <numbers>
#include <sstream>

namespace {
const sf::Color ink(222, 231, 236), muted(142, 161, 174), accent(74, 211, 176);
std::wstring number(double value, int precision = 2) {
    std::wostringstream stream;
    stream << std::fixed << std::setprecision(precision) << value;
    return stream.str();
}

void text(sf::RenderTarget& target, const sf::Font& font, const std::wstring& value,
          float x, float y, unsigned size = 17, sf::Color color = ink) {
    sf::Text label(font, sf::String(value), size);
    label.setPosition({x, y});
    label.setFillColor(color);
    target.draw(label);
}

void box(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color color) {
    sf::RectangleShape shape({w, h});
    shape.setPosition({x, y});
    shape.setFillColor(color);
    target.draw(shape);
}

void line(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, sf::Color color, float width = 1) {
    if (width > 1) {
        const auto d = b - a;
        sf::RectangleShape shape({std::sqrt(d.x*d.x + d.y*d.y), width});
        shape.setOrigin({0, width/2});
        shape.setPosition(a);
        shape.setRotation(sf::radians(std::atan2(d.y, d.x)));
        shape.setFillColor(color);
        target.draw(shape);
        return;
    }
    const sf::Vertex vertices[] = {{a, color}, {b, color}};
    target.draw(vertices, 2, sf::PrimitiveType::Lines);
}

void drawArrow(sf::RenderTarget& target, sf::Vector2f tip, sf::Vector2f direction, float size) {
    const auto tail = tip - direction * (0.8f * size);
    const sf::Color dark(22,38,42), light(255,242,206);
    const float width = std::max(2.f, size * 0.02f);
    line(target, tail, tip, dark, width + 2);
    line(target, tail, tip, light, width);
    for (float side : {-1.f, 1.f}) {
        const auto offset = direction.perpendicular() * (side * size * 0.07f);
        line(target, tip, tip - direction * (size * 0.14f) + offset, dark, width + 1);
        line(target, tail + direction * (size * 0.16f), tail + offset, sf::Color(194,77,49), width + 1);
    }
}
}

Renderer::Renderer(const std::filesystem::path& assets) : font("C:/Windows/Fonts/segoeui.ttf") {
    for (int i = 0; i < levelCount; ++i) {
        if (!backgrounds[i].loadFromFile(assets / ("level" + std::to_string(i + 1) + ".png")))
            throw std::runtime_error("Cannot load level background from assets");
        backgrounds[i].setSmooth(true);
    }
}

void Renderer::drawBackground(sf::RenderTarget& target, int level, sf::FloatRect area) const {
    const auto size = backgrounds[level].getSize();
    const float scale = std::max(area.size.x / size.x, area.size.y / size.y);
    const sf::Vector2i crop{static_cast<int>(area.size.x / scale), static_cast<int>(area.size.y / scale)};
    sf::Sprite picture(backgrounds[level], sf::IntRect{
        {(static_cast<int>(size.x) - crop.x) / 2, (static_cast<int>(size.y) - crop.y) / 2}, crop});
    picture.setPosition(area.position);
    picture.setScale({area.size.x / crop.x, area.size.y / crop.y});
    target.draw(picture);
}

sf::Vector2f SceneView::screen(Vec2 point) const {
    return {static_cast<float>(x + point.x * scale), static_cast<float>(y - point.y * scale)};
}

Vec2 SceneView::world(sf::Vector2i mouse) const {
    return {(mouse.x - x) / scale, (y - mouse.y) / scale};
}

SceneView Renderer::sceneView(const Game& game) const {
    if (zoom > 1) return camera;
    // При настройке полигона масштаб постоянный; в полёте помещаем весь путь.
    double maxX = game.level.movableTarget ? sandboxMaxX + 5 : std::max(40.0, game.target.center.x + 5);
    double maxY = game.level.movableTarget ? sandboxMaxY + 2 : std::max(15.0, game.target.center.y + 2);
    if (game.level.movableTarget && game.arrow.time == 0) return {std::min(1010 / maxX, 390 / maxY)};
    for (const auto& point : game.samples) { maxX = std::max(maxX, point.x + 2); maxY = std::max(maxY, point.y + 2); }
    maxX = std::max(maxX, game.arrow.position.x + 2);
    maxY = std::max(maxY, game.arrow.position.y + 2);
    return {std::min(1010 / maxX, 390 / maxY)};
}

void Renderer::zoomAt(const Game& game, sf::Vector2i mouse, float delta) {
    const auto old = sceneView(game);
    const auto focus = old.world(mouse);
    const double next = std::clamp(zoom * std::pow(1.25, delta), 1.0, 8.0);
    if (next <= 1.00001) { resetZoom(); return; }
    camera.scale = old.scale * next / zoom;
    zoom = next;
    // Оставляем точку под курсором на месте и сохраняем место для лука у левого края.
    camera.x = std::clamp(mouse.x - focus.x * camera.scale, 1180 - 1090 * zoom, 90 * zoom);
    camera.y = std::clamp(mouse.y + focus.y * camera.scale, 520.0, 95 + 425 * zoom);
    if (std::abs(focus.x) < 1.5 && focus.y < 2.5) {
        camera.x = std::max(camera.x, 1.3 * camera.scale + 15);
        camera.y = 520;
    }
}

bool Renderer::targetAt(sf::Vector2i mouse, const Game& game) const {
    const auto view = sceneView(game);
    const auto center = view.screen(game.target.center);
    return std::abs(mouse.x - center.x) <= std::max(12.0, view.scale * 0.72) &&
        std::abs(mouse.y - center.y) <= game.target.halfHeight * view.scale + 8;
}

bool Renderer::sceneAt(sf::Vector2i mouse) const {
    return mouse.x >= 0 && mouse.x < 1180 && mouse.y >= 95 && mouse.y <= 550;
}

void Renderer::draw(sf::RenderWindow& window, const Game& game) const {
    const auto& arrow = game.arrow;
    const auto view = sceneView(game);
    const double scale = view.scale;
    auto screen = [&](Vec2 point) { return view.screen(point); };
    const sf::Color forest(22, 47, 42), cream(255, 242, 211), gold(229, 181, 113);
    window.clear(forest);
    drawBackground(window, game.levelIndex, {{0,0},{1180,550}});
    box(window, 0, 0, 1180, 550, sf::Color(13, 33, 38, 45));
    if (view.y < 550) {
        const float ground = static_cast<float>(view.y);
        box(window, 0, ground, 1180, 550-ground, sf::Color(19,43,40,130));
        line(window, {0,ground}, {1180,ground}, sf::Color(249,231,181,160));
    }
    const auto center = screen(game.target.center);
    const float radius = static_cast<float>(game.target.halfHeight * scale);
    // Вытянутые кольца показывают мишень сбоку. Её высота совпадает с зоной попадания.
    for (int i = 0; i < 5; ++i) {
        const float r = radius * (1.f - i * 0.2f);
        sf::CircleShape ring(r, 48);
        ring.setOrigin({r,r});
        ring.setScale({0.72f,1});
        ring.setPosition(center);
        ring.setFillColor(i == 0 ? forest : i == 2 ? sf::Color(186,69,46) : i == 4 ? gold : cream);
        window.draw(ring);
    }

    const float angle = static_cast<float>(game.shot.angle * std::numbers::pi / 180);
    const sf::Vector2f forward{std::cos(angle), -std::sin(angle)};
    const float size = std::max(30.f, static_cast<float>(scale));
    const auto start = screen(game.level.start);
    const sf::Color bowOutline(23,47,43);
    const auto grip = start - forward * (size * 0.15f);
    const auto string = grip - forward * (size * static_cast<float>(game.shot.draw));
    for (float side : {-1.f,1.f}) {
        const auto end = grip + forward.perpendicular() * (side*size*0.65f) - forward * (size*0.18f);
        const auto bend = grip + forward.perpendicular() * (side*size*0.34f);
        line(window, end, string, cream, 1.5f);
        for (auto point : {end, grip}) {
            line(window, point, bend, bowOutline, 5);
            line(window, point, bend, gold, 3);
        }
    }
    for (std::size_t i = 1; showTrajectory && i < game.samples.size(); ++i)
        line(window, screen({game.samples[i-1].x, game.samples[i-1].y}),
            screen({game.samples[i].x, game.samples[i].y}), sf::Color(255, 242, 206));
    const double speed = arrow.velocity.length();
    const sf::Vector2f direction = speed > 1e-12 ?
        sf::Vector2f{static_cast<float>(arrow.velocity.x/speed), static_cast<float>(-arrow.velocity.y/speed)} : forward;
    drawArrow(window, screen(arrow.position), direction, size);
    box(window, 0, 550, 1180, 210, forest);
    panel(window, {{20,18},{54,54}}, forest);
    text(window, font, L"←", 30, 21, 31, cream);
    panel(window, {{84,18},{335,54}}, sf::Color(19,43,40,222));
    text(window, font, L"ИСПЫТАНИЕ  0" + std::to_wstring(game.levelIndex+1) +
        L"     ·     Попыток  " + std::to_wstring(game.attempts[game.levelIndex]), 100, 21, 13, gold);
    text(window, font, game.level.name, 100, 39, 19, cream);
    if (showStats) {
        panel(window, {{441,18},{719,54}}, sf::Color(19,43,40,222));
        auto stat = [&](float x, const wchar_t* name, double value, const wchar_t* unit) {
            text(window, font, name, x, 20, 13, gold);
            text(window, font, number(value) + unit, x, 38, 19, cream);
        };
        stat(460, L"Скорость", arrow.velocity.length(), L" м/с");
        stat(605, L"Высота", arrow.position.y, L" м");
        stat(740, L"Макс. высота", game.maxHeight, L" м");
        stat(888, L"Время", arrow.time, L" с");
        stat(1010, L"Энергия", energy(arrow,game.physics), L" Дж");
    }
    text(window, font, zoom > 1 ? L"×" + number(zoom, 2) + L"   ·   СКМ — сброс" : L"Колесо — масштаб",
        981, 558, 15, cream);
    const bool finished = game.result != ShotResult::None;
    std::wstring status = game.level.movableTarget ? L"Перетащите мишень мышью" : L"Попадите в мишень";
    if (game.playing) status = game.slow ? L"Полёт   ×0,1" : L"Полёт";
    else if (game.result == ShotResult::Hit) status = L"Попадание";
    else if (game.result == ShotResult::Miss) status = L"Промах";
    else if (game.result == ShotResult::TimeLimit) status = L"Прошло 60 с";
    else if (arrow.time > 0) status = L"Пауза";
    if (game.completed[game.levelIndex] && !game.playing) status += L"   ·   Enter — далее";
    if (cards.editing >= 0) status = L"Введите число   ·   Enter — применить   ·   Esc — отменить";
    if (!game.message.empty()) status = game.message;
    text(window, font, status, 26, 557, 17, cream);
    text(window, font, L"Мишень   " + number(game.target.center.x,1) + L" м   ×   " +
        number(game.target.center.y,1) + L" м", 740, 558, 15, cream);
    cards.draw(window, font, game);
    const bool hover = action.contains(sf::Mouse::getPosition(window));
    panel(window, sf::FloatRect(action), hover ? cream : gold);
    const wchar_t* caption = finished ? L"Новый выстрел" : game.playing ? L"Пауза" :
        arrow.time > 0 ? L"Продолжить" : L"Выстрелить";
    sf::Text button(font, caption, 22);
    button.setStyle(sf::Text::Bold);
    button.setFillColor(forest);
    button.setPosition({1044-button.getLocalBounds().size.x/2, 643});
    window.draw(button);
    text(window, font, finished ? L"R" : L"ПРОБЕЛ", finished ? 1039.f : 1017.f, 682, 13, forest);
    window.display();
}
