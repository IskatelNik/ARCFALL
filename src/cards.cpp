#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace {
const wchar_t* names[] = {L"Угол", L"Натяжение", L"Масса", L"Плотность", L"Гравитация"};
const wchar_t* units[] = {L"°", L"см", L"г", L"кг/м³", L"м/с²"};
const double factor[] = {1, 100, 1000, 1, 1};
const sf::Color dark(32, 63, 54), green(67, 109, 91), gold(238, 181, 100);

int left(int i) { return 25 + i * 180; }

std::wstring formatValue(double value) {
    std::wostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    auto s = out.str();
    while (s.back() == L'0') s.pop_back();
    if (s.back() == L'.') s.pop_back();
    return s;
}

void slide(Game& game, int x) {
    const int i = game.selected;
    const auto range = game.level.ranges[i];
    const double t = std::clamp((x - left(i) - 16) / 138.0, 0.0, 1.0);
    const double value = range.minimum + t * (range.maximum - range.minimum);
    game.setParameter(std::round(value * factor[i] * 100) / (factor[i] * 100));
}
}

int Cards::at(sf::Vector2i mouse) const {
    for (int i = 0; i < cardCount; ++i)
        if (sf::IntRect{{left(i), 590}, {170, 144}}.contains(mouse)) return i;
    return -1;
}

bool Cards::handle(const sf::Event& event, Game& game) {
    using Key = sf::Keyboard::Scancode;
    if (event.is<sf::Event::FocusLost>()) { editing = sliding = -1; return false; }
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        sliding = -1;
        if (editing < 0) return false;
        if (key->scancode == Key::Escape) { editing = -1; game.message.clear(); }
        else if (key->scancode == Key::Backspace && !input.empty()) input.pop_back();
        else if (key->scancode == Key::Comma || key->scancode == Key::Period ||
                 key->scancode == Key::NumpadDecimal) {
            if (input.size() < 5 && input.find(L'.') == std::wstring::npos) input += L'.';
        }
        else if (key->scancode == Key::Enter || key->scancode == Key::NumpadEnter) {
            if (input.empty() || input == L".") { editing = -1; return true; }
            const auto range = game.level.ranges[editing];
            const double value = std::stod(input) / factor[editing];
            if (value < range.minimum || value > range.maximum) {
                game.message = L"Введите число в пределах карточки";
                return true;
            }
            game.setParameter(value);
            editing = -1;
        }
        return true;
    }
    if (const auto* typed = event.getIf<sf::Event::TextEntered>(); typed && editing >= 0) {
        auto c = typed->unicode;
        if (c == U',') c = U'.';
        const auto dot = input.find(L'.');
        if (input.size() < 6 && (dot == std::wstring::npos || input.size() - dot <= 2)
            && ((c >= U'0' && c <= U'9') || (c == U'.' && dot == std::wstring::npos)))
            input += static_cast<wchar_t>(c);
        return true;
    }
    if (const auto* mouse = event.getIf<sf::Event::MouseMoved>(); mouse && sliding >= 0) {
        slide(game, mouse->position.x);
        return true;
    }
    if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>())
        if (release->button == sf::Mouse::Button::Left) sliding = -1;
    const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
    if (!click) return false;
    sliding = -1;
    if (editing >= 0) { editing = -1; game.message.clear(); }
    const int i = at(click->position);
    if (i < 0 || click->button != sf::Mouse::Button::Left) return false;
    if (!game.canEdit()) { game.message = L"Сначала R — новый выстрел"; return true; }
    game.selected = i;
    const auto range = game.level.ranges[i];
    if (range.minimum == range.maximum) { game.message = L"Угол задан уровнем"; return true; }
    game.message.clear();
    if (click->position.y >= 694) {
        sliding = i;
        slide(game, click->position.x);
    } else {
        editing = i;
        input.clear();
    }
    return true;
}

void Cards::draw(sf::RenderWindow& window, const sf::Font& font, const Game& game) const {
    const int hover = at(sf::Mouse::getPosition(window));
    const auto values = game.parameterValues();
    for (int i = 0; i < cardCount; ++i) {
        const auto range = game.level.ranges[i];
        const bool fixed = range.minimum == range.maximum;
        const bool open = editing == i || sliding == i || hover == i;
        const float x = static_cast<float>(left(i)), y = open ? 590.f : 616.f;
        panel(window, {{x,y},{170,734-y}}, open ? gold : sf::Color(185,202,181), 10);
        panel(window, {{x+2,y+2},{166,730-y}}, sf::Color(232,237,218), 8);
        auto label = [&](const std::wstring& s, float dx, float top, unsigned size) {
            sf::Text text(font, sf::String(s), size);
            text.setPosition({x+dx,top});
            text.setFillColor(dark);
            if (size >= 24) text.setStyle(sf::Text::Bold);
            window.draw(text);
        };
        label(names[i], 14, y+10, 16);
        // Пять пиктограмм из простых линий.
        auto stroke = [&](float a, float b, float c, float d) {
            const sf::Vector2f delta{c-a,d-b};
            sf::RectangleShape bar({delta.length(), 2.5f});
            bar.setPosition({x+132+a,y+13+b});
            bar.setRotation(delta.angle());
            bar.setFillColor(green);
            window.draw(bar);
        };
        if (i == 0) { stroke(1,18,23,18); stroke(1,18,19,1); stroke(12,9,16,17); }
        if (i == 1) { stroke(0,10,23,10); stroke(0,10,6,4); stroke(0,10,6,16); stroke(23,10,17,4); stroke(23,10,17,16); }
        if (i == 2) { stroke(5,6,18,6); stroke(5,6,1,19); stroke(18,6,22,19); stroke(1,19,22,19); stroke(8,2,15,2); }
        if (i == 3) { stroke(1,4,18,4); stroke(5,10,23,10); stroke(0,16,14,16); stroke(18,4,15,0); }
        if (i == 4) { stroke(11,0,11,18); stroke(11,18,3,10); stroke(11,18,19,10); }
        if (open) label(fixed ? L"Задано уровнем" : formatValue(range.minimum*factor[i]) + L" – " +
            formatValue(range.maximum*factor[i]), 14, y+35, 13);
        const auto value = formatValue(values[i]*factor[i]);
        label(editing == i ? input + L"|" : value, 14, 651, editing == i ? 25 : 30);
        label(units[i], 115, 666, 15);
        if (fixed) { label(L"Фиксировано", 14, 698, 14); continue; }
        panel(window, {{x+16,708},{138,5}}, sf::Color(170,190,171), 2);
        const float t = static_cast<float>((values[i]-range.minimum)/(range.maximum-range.minimum));
        if (t > 0) panel(window, {{x+16,708},{138*t,5}}, green, 0);
        sf::CircleShape knob(7);
        knob.setPosition({x+9+138*t,703});
        knob.setFillColor(game.canEdit() ? green : sf::Color(143,156,146));
        window.draw(knob);
        if (game.selected == i) panel(window, {{x+15, y+4},{32,3}}, green, 1);
    }
}
