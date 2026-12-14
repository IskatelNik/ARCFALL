#pragma once
#include "game.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>

enum class Screen { MainMenu, Levels, Settings, Playing };

void panel(sf::RenderTarget& target, sf::FloatRect area, sf::Color color, float radius = 10);

constexpr int cardCount = 5;
struct Cards {
    int editing = -1, sliding = -1;
    std::wstring input;
    int at(sf::Vector2i mouse) const;
    bool handle(const sf::Event& event, Game& game);
    void draw(sf::RenderWindow& window, const sf::Font& font, const Game& game) const;
};

// Одна система координат для рисунка и перетаскивания мышью.
struct SceneView {
    double scale = 1;
    double x = 90, y = 520;
    sf::Vector2f screen(Vec2 point) const;
    Vec2 world(sf::Vector2i mouse) const;
};

class Renderer {
public:
    explicit Renderer(const std::filesystem::path& assets);
    void draw(sf::RenderWindow& window, const Game& game) const;
    void drawMenu(sf::RenderWindow& window, Screen screen, const Game& game) const;
    int menuButtonAt(Screen screen, sf::Vector2i mouse) const;
    bool showTrajectory = true, showStats = true;
    Cards cards;
    const sf::IntRect action{{934, 628}, {220, 92}};
    void zoomAt(const Game& game, sf::Vector2i mouse, float delta);
    void resetZoom() { zoom = 1; }
    SceneView sceneView(const Game& game) const;
    bool targetAt(sf::Vector2i mouse, const Game& game) const;
    bool sceneAt(sf::Vector2i mouse) const;

private:
    double zoom = 1;
    SceneView camera;
    sf::Font font;
    std::array<sf::Texture, levelCount> backgrounds;
    void drawBackground(sf::RenderTarget& target, int level, sf::FloatRect area) const;
};
