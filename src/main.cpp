#include "game.hpp"
#include "renderer.hpp"
#include <iostream>
#define NOMINMAX
#include <Windows.h>

int main() try {
    sf::RenderWindow window(sf::VideoMode({1180, 760}), "ARCFALL", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    Game game;
    // Ресурсы лежат рядом с exe, независимо от папки, из которой его запустили.
    wchar_t executable[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, executable, MAX_PATH)) throw std::runtime_error("Cannot locate executable");
    Renderer renderer(std::filesystem::path(executable).parent_path() / "assets");
    Screen screen = Screen::MainMenu;
    sf::Clock clock;
    bool draggingTarget = false;
    bool aiming = false;
    Vec2 dragOffset;
    while (window.isOpen()) {
        const double elapsed = clock.restart().asSeconds();
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            if (event->is<sf::Event::FocusLost>()) { draggingTarget = false; aiming = false; game.playing = false; }
            if (screen != Screen::Playing) {
                renderer.resetZoom();
                if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>();
                    mouse && mouse->button == sf::Mouse::Button::Left) {
                    const int button = renderer.menuButtonAt(screen, mouse->position);
                    if (button == -2) screen = Screen::MainMenu;
                    else if (button >= 0) {
                        if (screen == Screen::MainMenu) {
                            if (button == 0) screen = Screen::Levels;
                            else if (button == 1) screen = Screen::Settings;
                            else window.close();
                        } else if (screen == Screen::Levels) {
                            game.selectLevel(button);
                            screen = Screen::Playing;
                        } else {
                            if (button == 0) renderer.showTrajectory = !renderer.showTrajectory;
                            else renderer.showStats = !renderer.showStats;
                        }
                    }
                }
                if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    using Key = sf::Keyboard::Scancode;
                    if (key->scancode == Key::Escape) screen = Screen::MainMenu;
                    else if (key->scancode == Key::Enter && screen == Screen::MainMenu) screen = Screen::Levels;
                    else if (screen == Screen::Levels && key->scancode >= Key::F1 && key->scancode <= Key::F4) {
                        game.selectLevel(static_cast<int>(key->scancode) - static_cast<int>(Key::F1));
                        screen = Screen::Playing;
                    }
                }
                continue;
            }
            if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
                if (wheel->wheel == sf::Mouse::Wheel::Vertical && renderer.sceneAt(wheel->position)
                    && !draggingTarget && !aiming && renderer.cards.sliding < 0)
                    renderer.zoomAt(game, wheel->position, wheel->delta);
                continue;
            }
            if (renderer.cards.handle(*event, game)) continue;
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    if (renderer.menuButtonAt(screen, mouse->position) == -2) {
                        screen = Screen::Levels;
                        game.playing = false;
                        draggingTarget = aiming = false;
                        continue;
                    }
                    if (renderer.action.contains(mouse->position)) {
                        if (game.result != ShotResult::None) game.reset();
                        else game.togglePause();
                    } else if (game.level.movableTarget && renderer.targetAt(mouse->position, game)) {
                        if (game.canEdit()) {
                            draggingTarget = true;
                            dragOffset = game.target.center - renderer.sceneView(game).world(mouse->position);
                        } else game.message = L"Сначала R — новый выстрел";
                    } else if (renderer.sceneAt(mouse->position)) {
                        aiming = game.canEdit();
                        if (aiming && game.result != ShotResult::None) game.reset();
                        game.aimAt(renderer.sceneView(game).world(mouse->position));
                    }
                } else if (mouse->button == sf::Mouse::Button::Middle && renderer.sceneAt(mouse->position)) {
                    renderer.resetZoom();
                    draggingTarget = aiming = false;
                } else if (mouse->button == sf::Mouse::Button::Right && renderer.sceneAt(mouse->position)) {
                    aiming = false;
                    draggingTarget = false;
                    game.togglePause();
                }
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseMoved>()) {
                if (draggingTarget) game.moveTarget(renderer.sceneView(game).world(mouse->position) + dragOffset);
                else if (aiming && renderer.sceneAt(mouse->position))
                    game.aimAt(renderer.sceneView(game).world(mouse->position));
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>())
                if (mouse->button == sf::Mouse::Button::Left) { draggingTarget = false; aiming = false; }
            const auto* key = event->getIf<sf::Event::KeyPressed>();
            if (!key) continue;
            draggingTarget = false;
            aiming = false;
            using Key = sf::Keyboard::Scancode;
            if (key->scancode >= Key::F1 && key->scancode <= Key::F4) renderer.resetZoom();
            switch (key->scancode) {
                case Key::Escape: screen = Screen::Levels; game.playing = false; break;
                case Key::Space: game.togglePause(); break;
                case Key::F1: game.selectLevel(0); break;
                case Key::F2: game.selectLevel(1); break;
                case Key::F3: game.selectLevel(2); break;
                case Key::F4: game.selectLevel(3); break;
                case Key::Enter:
                    if (game.completed[game.levelIndex]) renderer.resetZoom();
                    game.nextLevel();
                    break;
                case Key::R: game.reset(); break;
                case Key::N: game.singleStep(); break;
                case Key::S: game.slow = !game.slow; break;
                case Key::Up: game.selected = (game.selected + cardCount - 1) % cardCount; break;
                case Key::Down: game.selected = (game.selected + 1) % cardCount; break;
                case Key::Left: game.changeParameter(-1); break;
                case Key::Right: game.changeParameter(1); break;
                case Key::E: game.saveCsv(); break;
                default: break;
            }
        }
        if (!window.isOpen()) break;
        if (screen == Screen::Playing) {
            game.update(elapsed);
            renderer.draw(window, game);
        } else renderer.drawMenu(window, screen, game);
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
