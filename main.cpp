#include <SFML/Graphics.hpp>
#include <deque>
#include <vector>
#include <iostream>
#include <ctime>
#include <optional>
#include <string>
#include <cstdint>

const int TILE_SIZE = 25;
const int GRID_W = 32;
const int GRID_H = 24;

enum class GameState { Menu, Playing, Paused, GameOver };
enum class Direction { Up, Down, Left, Right };

struct Point {
    int x, y;
    bool operator==(const Point& other) const { return x == other.x && y == other.y; }
};

class SnakeGame {
public:
    std::deque<Point> snake;
    Point food;
    Direction dir;
    int score;
    GameState state;

    SnakeGame() { state = GameState::Menu; reset(); }
    void reset() {
        snake = { {15, 12}, {14, 12}, {13, 12} };
        dir = Direction::Right;
        score = 0;
        spawnFood();
    }
    void spawnFood() {
        food.x = 1 + std::rand() % (GRID_W - 2);
        food.y = 1 + std::rand() % (GRID_H - 2);
    }
    void update() {
        if (state != GameState::Playing) return;
        Point head = snake.front();
        if (dir == Direction::Up) head.y--;
        if (dir == Direction::Down) head.y++;
        if (dir == Direction::Left) head.x--;
        if (dir == Direction::Right) head.x++;
        if (head.x <= 0 || head.x >= GRID_W - 1 || head.y <= 0 || head.y >= GRID_H - 1) {
            state = GameState::GameOver; return;
        }
        for (const auto& seg : snake) { if (head == seg) { state = GameState::GameOver; return; } }
        snake.push_front(head);
        if (head == food) { score += 10; spawnFood(); }
        else { snake.pop_back(); }
    }
};

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Snake Pro - Round & Stable Text");
    window.setFramerateLimit(60);

    sf::Font font;
    std::vector<std::string> paths = { "/System/Library/Fonts/Cache/PingFang.ttc", "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Helvetica.ttc" };
    for (const auto& p : paths) { if (font.openFromFile(p)) break; }

    // --- 核心修复：预先声明所有 Text 对象，避免在循环中反复创建 ---
    sf::Text uiText(font, "", 20);
    uiText.setFillColor(sf::Color::Yellow);
    uiText.setPosition({40.f, 40.f});

    sf::Text centerText(font, "", 40);
    centerText.setFillColor(sf::Color::White);

    SnakeGame game;
    sf::Clock clock;
    float timer = 0.0f;
    float delay = 0.12f;

    while (window.isOpen()) {
        float dt = clock.getElapsedTime().asSeconds();
        clock.restart();
        timer += dt;

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) {
                // 空格逻辑：菜单->开始，游戏中->暂停，暂停->恢复，死亡->重开
                if (kp->code == sf::Keyboard::Key::Space) {
                    if (game.state == GameState::Menu) { game.reset(); game.state = GameState::Playing; }
                    else if (game.state == GameState::Playing) { game.state = GameState::Paused; }
                    else if (game.state == GameState::Paused) { game.state = GameState::Playing; }
                    else if (game.state == GameState::GameOver) { game.reset(); game.state = GameState::Playing; }
                }
                if (game.state == GameState::Playing) {
                    if (kp->code == sf::Keyboard::Key::W && game.dir != Direction::Down) game.dir = Direction::Up;
                    if (kp->code == sf::Keyboard::Key::S && game.dir != Direction::Up) game.dir = Direction::Down;
                    if (kp->code == sf::Keyboard::Key::A && game.dir != Direction::Right) game.dir = Direction::Left;
                    if (kp->code == sf::Keyboard::Key::D && game.dir != Direction::Left) game.dir = Direction::Right;
                    if (kp->code == sf::Keyboard::Key::Equal) delay = std::max(0.04f, delay - 0.02f);
                    if (kp->code == sf::Keyboard::Key::Hyphen) delay = std::min(0.30f, delay + 0.02f);
                }
            }
        }

        if (timer > delay && game.state == GameState::Playing) { game.update(); timer = 0; }

        window.clear(sf::Color(30, 30, 30));

        // --- 1. 先画背景与游戏元素 ---
        if (game.state != GameState::Menu) {
            // 画墙
            for (int i = 0; i < GRID_W; i++) {
                for (int j = 0; j < GRID_H; j++) {
                    if (i==0 || i==GRID_W-1 || j==0 || j==GRID_H-1) {
                        sf::RectangleShape b({TILE_SIZE-1.f, TILE_SIZE-1.f});
                        b.setPosition({(float)i*TILE_SIZE, (float)j*TILE_SIZE});
                        b.setFillColor(sf::Color(100, 50, 50));
                        window.draw(b);
                    }
                }
            }
            // 画食物
            sf::CircleShape f(TILE_SIZE/2.f - 2.f);
            f.setFillColor(sf::Color::Red);
            f.setPosition({(float)game.food.x*TILE_SIZE+2.f, (float)game.food.y*TILE_SIZE+2.f});
            window.draw(f);

            // 画圆润的蛇
            for (size_t i = 0; i < game.snake.size(); i++) {
                float x = (float)game.snake[i].x * TILE_SIZE;
                float y = (float)game.snake[i].y * TILE_SIZE;
                sf::CircleShape dot(TILE_SIZE/2.f - 1.f);
                float r = (float)i / (game.snake.size() > 0 ? game.snake.size() : 1);

                if (i == 0) { // 蛇头
                    dot.setFillColor(sf::Color(0, 255, 200));
                    dot.setPosition({x+0.5f, y+0.5f});
                    window.draw(dot);
                    // 眼睛
                    sf::CircleShape eye(2.2f); eye.setFillColor(sf::Color::Black);
                    if (game.dir == Direction::Left || game.dir == Direction::Right) {
                        eye.setPosition({x+12, y+5}); window.draw(eye);
                        eye.setPosition({x+12, y+15}); window.draw(eye);
                    } else {
                        eye.setPosition({x+5, y+12}); window.draw(eye);
                        eye.setPosition({x+15, y+12}); window.draw(eye);
                    }
                } else { // 圆润渐变蛇身
                    dot.setFillColor(sf::Color(0, (uint8_t)(200*(1-r)), (uint8_t)(255*(1-r))));
                    dot.setPosition({x+1.f, y+1.f});
                    window.draw(dot);
                }
            }
        }

        // --- 2. 核心修复：UI 逻辑绝对置顶渲染 ---
        if (game.state == GameState::Menu) {
            centerText.setString("SNAKE PRO\n\n[SPACE] TO START");
            centerText.setPosition({200.f, 220.f});
            centerText.setFillColor(sf::Color::Cyan);
            window.draw(centerText);
        }
        else {
            // 实时更新 Score UI
            int lvl = (int)((0.30f - delay) / 0.26f * 9) + 1;
            uiText.setString("Score: " + std::to_string(game.score) + "  Speed: Lvl " + std::to_string(lvl));
            window.draw(uiText);

            if (game.state == GameState::Paused) {
                sf::RectangleShape mask({800.f, 600.f});
                mask.setFillColor(sf::Color(0, 0, 0, 150));
                window.draw(mask);
                centerText.setString("PAUSED\n\n[SPACE] TO RESUME");
                centerText.setPosition({210.f, 220.f});
                centerText.setFillColor(sf::Color::White);
                window.draw(centerText);
            }
            else if (game.state == GameState::GameOver) {
                sf::RectangleShape mask({800.f, 600.f});
                mask.setFillColor(sf::Color(0, 0, 0, 200));
                window.draw(mask);
                centerText.setString("GAME OVER\n\nScore: " + std::to_string(game.score) + "\n[SPACE] RESTART");
                centerText.setPosition({220.f, 180.f});
                centerText.setFillColor(sf::Color::Red);
                window.draw(centerText);
            }
        }
        window.display();
    }
    return 0;
}

