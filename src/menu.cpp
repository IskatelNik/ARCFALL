#include "renderer.hpp"
#include <cmath>
#include <numbers>

namespace {

const sf::Color cream(246, 232, 203), muted(166, 187, 190), gold(213, 168, 105);

void label(sf::RenderTarget& target, const sf::Font& font, const std::wstring& value,
           float x, float y, unsigned size, sf::Color color = cream) {
    sf::Text text(font, sf::String(value), size);
    text.setPosition({x, y});
    text.setFillColor(color);
    if (size >= 22) text.setStyle(sf::Text::Bold);
    target.draw(text);
}

}

void panel(sf::RenderTarget& target, sf::FloatRect area, sf::Color color, float radius) {
    sf::ConvexShape shape(24);
    const auto p = area.position, s = area.size;
    const sf::Vector2f centers[] = {{p.x+s.x-radius, p.y+radius}, {p.x+s.x-radius, p.y+s.y-radius},
        {p.x+radius, p.y+s.y-radius}, {p.x+radius, p.y+radius}};
    for (int corner = 0; corner < 4; ++corner)
        for (int step = 0; step < 6; ++step) {
            const float angle = (-90.f + corner * 90.f + step * 18.f) * std::numbers::pi_v<float> / 180;
            shape.setPoint(corner * 6 + step, centers[corner] + sf::Vector2f{std::cos(angle), std::sin(angle)} * radius);
        }
    shape.setFillColor(color);
    target.draw(shape);
}

namespace {
void polygon(sf::RenderTarget& target, std::initializer_list<sf::Vector2f> points, sf::Color color) {
    sf::ConvexShape shape(points.size());
    std::size_t i = 0;
    for (const auto point : points) shape.setPoint(i++, point);
    shape.setFillColor(color);
    target.draw(shape);
}

void stroke(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, sf::Color color, float width = 4) {
    const auto d = b - a;
    sf::RectangleShape shape({std::sqrt(d.x*d.x+d.y*d.y), width});
    shape.setOrigin({0, width/2});
    shape.setPosition(a);
    shape.setRotation(sf::radians(std::atan2(d.y, d.x)));
    shape.setFillColor(color);
    target.draw(shape);
}

sf::FloatRect mainButton(int i) { return {{100, 300.f + i * 86}, {405, 64}}; }
sf::FloatRect levelCard(int i) { return {{48.f + i * 278, 235}, {250, 365}}; }
sf::FloatRect settingButton(int i) { return {{260, 275.f + i * 100}, {660, 70}}; }
const sf::FloatRect backButton{{28, 20}, {300, 65}};
}

// -1 — пустое место, -2 — назад; остальные числа — номер кнопки.
int Renderer::menuButtonAt(Screen screen, sf::Vector2i mouse) const {
    const sf::Vector2f point{static_cast<float>(mouse.x), static_cast<float>(mouse.y)};
    if (screen == Screen::Playing) return sf::IntRect{{20, 18}, {54, 54}}.contains(mouse) ? -2 : -1;
    if (screen != Screen::MainMenu && backButton.contains(point)) return -2;
    if (screen == Screen::MainMenu)
        for (int i = 0; i < 3; ++i) if (mainButton(i).contains(point)) return i;
    if (screen == Screen::Levels)
        for (int i = 0; i < levelCount; ++i) if (levelCard(i).contains(point)) return i;
    if (screen == Screen::Settings)
        for (int i = 0; i < 2; ++i) if (settingButton(i).contains(point)) return i;
    return -1;
}

void Renderer::drawMenu(sf::RenderWindow& window, Screen screen, const Game& game) const {
    window.clear(sf::Color(24, 38, 43));
    const int hovered = menuButtonAt(screen, sf::Mouse::getPosition(window));
    if (screen == Screen::MainMenu) {
        const sf::Vertex sky[] = {{{0, 0}, sf::Color(38, 63, 70)}, {{1180, 0}, sf::Color(38, 63, 70)},
            {{0, 760}, sf::Color(171, 152, 108)}, {{1180, 760}, sf::Color(171, 152, 108)}};
        window.draw(sky, 4, sf::PrimitiveType::TriangleStrip);
        sf::CircleShape sun(96);
        sun.setPosition({815, 135});
        sun.setFillColor(sf::Color(245, 209, 146));
        window.draw(sun);
        polygon(window, {{0, 505}, {200, 320}, {430, 525}}, sf::Color(114, 139, 124));
        polygon(window, {{210, 550}, {545, 280}, {880, 550}}, sf::Color(114, 139, 124));
        polygon(window, {{660, 550}, {990, 295}, {1180, 480}, {1180, 640}}, sf::Color(114, 139, 124));
        polygon(window, {{0, 550}, {200, 410}, {570, 670}, {0, 700}}, sf::Color(72, 103, 93));
        polygon(window, {{200, 640}, {608, 410}, {1030, 640}}, sf::Color(72, 103, 93));
        polygon(window, {{680, 650}, {1050, 425}, {1180, 490}, {1180, 760}}, sf::Color(72, 103, 93));
        polygon(window, {{0, 610}, {300, 560}, {800, 640}, {1180, 580}, {1180, 760}, {0, 760}}, sf::Color(32, 61, 53));
        for (float x : {670.f, 765.f, 1045.f, 1120.f})
            polygon(window, {{x-52, 650}, {x, 465}, {x+52, 650}}, sf::Color(37, 69, 58));
        const sf::Color figure(23, 48, 44);
        sf::CircleShape head(18);
        head.setPosition({918, 520}); head.setFillColor(figure); window.draw(head);
        stroke(window, {936, 550}, {936, 615}, figure, 13);
        stroke(window, {936, 615}, {910, 660}, figure, 13);
        stroke(window, {936, 615}, {961, 660}, figure, 13);
        stroke(window, {936, 573}, {974, 557}, figure, 11);
        stroke(window, {936, 575}, {972, 588}, figure, 11);
        stroke(window, {985, 533}, {1005, 575}, gold);
        stroke(window, {1005, 575}, {985, 618}, gold);
        stroke(window, {985, 533}, {995, 575}, cream, 2);
        stroke(window, {995, 575}, {985, 618}, cream, 2);
        stroke(window, {962, 575}, {1030, 563}, cream, 3);
        panel(window, {{62, 85}, {485, 590}}, sf::Color(17, 44, 40, 220), 16);
        label(window, font, L"ARCFALL", 100, 125, 64);
        const wchar_t* names[] = {L"ИГРАТЬ", L"НАСТРОЙКИ", L"ВЫХОД"};
        for (int i = 0; i < 3; ++i) {
            const bool active = hovered == i;
            panel(window, mainButton(i), active ? gold : sf::Color(63, 88, 81, 200), 7);
            label(window, font, names[i], 125, 315.f + i * 86, 22, active ? figure : cream);
        }
    } else {
        label(window, font, L"← ГЛАВНОЕ МЕНЮ", 48, 40, 17, hovered == -2 ? gold : muted);
        if (screen == Screen::Levels) {
            label(window, font, L"Выберите испытание", 325, 120, 44);
            const wchar_t* names[] = {L"Знакомство", L"Фикс. угол", L"Натяжение", L"Полигон"};
            const wchar_t* descriptions[] = {L"Основы стрельбы", L"Найди решение", L"Ограниченная сила", L"Свободный режим"};
            for (int i = 0; i < levelCount; ++i) {
                const auto card = levelCard(i);
                const float x = card.position.x;
                const bool active = hovered == i || game.levelIndex == i;
                panel(window, card, active ? gold : sf::Color(62, 83, 91));
                panel(window, {{x+2, 237}, {246, 361}}, sf::Color(42, 59, 65), 8);
                drawBackground(window, i, {{x+3, 244}, {244, 185}});
                panel(window, {{x+10, 252}, {44, 32}}, sf::Color(24, 38, 43, 210), 5);
                label(window, font, L"0" + std::to_wstring(i+1), x+18, 253, 21);
                label(window, font, names[i], x+17, 445, 24);
                label(window, font, descriptions[i], x+17, 485, 17, muted);
                panel(window, {{x+17, 538}, {216, 43}}, active ? gold : sf::Color(64, 84, 91), 5);
                label(window, font, game.completed[i] ? L"Пройдено · снова" : L"Играть", x+42, 545, 18,
                    active ? sf::Color(28, 46, 43) : cream);
            }
            label(window, font, L"Каждое испытание — новые условия выстрела", 320, 675, 18, muted);
        } else {
            label(window, font, L"Настройки", 445, 140, 44);
            const wchar_t* names[] = {L"Показывать траекторию", L"Показатели полёта"};
            const bool values[] = {showTrajectory, showStats};
            for (int i = 0; i < 2; ++i) {
                panel(window, settingButton(i), hovered == i ? sf::Color(66, 88, 89) : sf::Color(42, 59, 65));
                label(window, font, names[i], 285, 291.f + i * 100, 23);
                label(window, font, values[i] ? L"ВКЛ" : L"ВЫКЛ", 805, 291.f + i * 100, 23, gold);
            }
            label(window, font, L"ЛКМ + движение — прицеливание   ·   ПКМ — пуск / пауза", 260, 510, 19, muted);
            label(window, font, L"R — новый выстрел   ·   Esc — назад", 260, 550, 19, muted);
        }
    }
    window.display();
}
