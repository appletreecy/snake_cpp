#include <SFML/Graphics.hpp>
#include <deque>
#include <random>
#include <chrono>
#include <optional>

struct Cell { int x, y; };
enum class Dir { Up, Down, Left, Right };

int main() {
    // ----- Game configuration -----
    const int cols = 24, rows = 24, cellPx = 24, border = 12;
    const unsigned width  = cols * cellPx + border * 2;
    const unsigned height = rows * cellPx + border * 2 + 50;
    const float tickSeconds = 0.10f;

    // SFML 3.x: VideoMode takes a Vector2u
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u{width, height}), "Snake (C++)");
    window.setFramerateLimit(60);

    // Random food generator
    std::mt19937 rng(static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<int> randCol(0, cols - 1);
    std::uniform_int_distribution<int> randRow(0, rows - 1);

    auto toPixel = [&](int gx, int gy) {
        return sf::Vector2f(static_cast<float>(border + gx * cellPx),
                            static_cast<float>(border + gy * cellPx));
    };
    auto spawnFood = [&](const std::deque<Cell>& snake) {
        while (true) {
            Cell f{randCol(rng), randRow(rng)};
            bool onSnake = false;
            for (auto& c : snake)
                if (c.x == f.x && c.y == f.y) { onSnake = true; break; }
            if (!onSnake) return f;
        }
    };

    // ----- Game state -----
    std::deque<Cell> snake{{cols/2, rows/2}, {cols/2 - 1, rows/2}, {cols/2 - 2, rows/2}};
    Dir dir = Dir::Right, nextDir = dir;
    bool alive = true, paused = false;
    int score = 0;
    Cell food = spawnFood(snake);

    // ----- Drawing setup -----
    sf::Font font;
    // Prefer a local font like assets/DejaVuSans.ttf
    (void)font.openFromFile("/System/Library/Fonts/Supplemental/Arial Unicode.ttf");

    sf::RectangleShape cellRect(sf::Vector2f(static_cast<float>(cellPx - 2),
                                             static_cast<float>(cellPx - 2)));
    cellRect.setOutlineThickness(1);
    cellRect.setOutlineColor(sf::Color(40,40,40));

    sf::RectangleShape borderRect(sf::Vector2f(static_cast<float>(cols * cellPx + 2),
                                               static_cast<float>(rows * cellPx + 2)));
    borderRect.setPosition(sf::Vector2f(static_cast<float>(border - 1),
                                        static_cast<float>(border - 1)));
    borderRect.setFillColor(sf::Color(20,20,20));
    borderRect.setOutlineThickness(2);
    borderRect.setOutlineColor(sf::Color(90,90,90));

    sf::Clock clock;
    float acc = 0.f;

    // ----- Main loop -----
    while (window.isOpen()) {
        // --- Handle events (SFML 3.x uses std::optional) ---
        while (const std::optional evt = window.pollEvent()) {
            if (evt->is<sf::Event::Closed>()) {
                window.close();
                continue;
            }

            if (const auto* kp = evt->getIf<sf::Event::KeyPressed>()) {
                using S = sf::Keyboard::Scancode;
                if (kp->scancode == S::Escape) window.close();
                if (kp->scancode == S::P)      paused = !paused;

                if (kp->scancode == S::R) {
                    snake = {{cols/2, rows/2}, {cols/2 - 1, rows/2}, {cols/2 - 2, rows/2}};
                    dir = Dir::Right; nextDir = dir;
                    alive = true; paused = false; score = 0;
                    food = spawnFood(snake);
                }

                auto setDir = [&](Dir d) {
                    if ((dir == Dir::Up && d == Dir::Down) ||
                        (dir == Dir::Down && d == Dir::Up) ||
                        (dir == Dir::Left && d == Dir::Right) ||
                        (dir == Dir::Right && d == Dir::Left))
                        return;
                    nextDir = d;
                };
                if (kp->scancode == S::Up    || kp->scancode == S::W) setDir(Dir::Up);
                if (kp->scancode == S::Down  || kp->scancode == S::S) setDir(Dir::Down);
                if (kp->scancode == S::Left  || kp->scancode == S::A) setDir(Dir::Left);
                if (kp->scancode == S::Right || kp->scancode == S::D) setDir(Dir::Right);
            }
        }

        // --- Update (fixed timestep) ---
        float dt = clock.restart().asSeconds();
        acc += dt;

        while (acc >= tickSeconds) {
            acc -= tickSeconds;
            if (!alive || paused) break;

            dir = nextDir;

            // Next head position
            Cell head = snake.front();
            switch (dir) {
                case Dir::Up:    head.y -= 1; break;
                case Dir::Down:  head.y += 1; break;
                case Dir::Left:  head.x -= 1; break;
                case Dir::Right: head.x += 1; break;
            }

            // Collisions
            if (head.x < 0 || head.x >= cols || head.y < 0 || head.y >= rows)
                alive = false;

            for (auto& c : snake)
                if (c.x == head.x && c.y == head.y) { alive = false; break; }

            if (!alive) break;

            snake.push_front(head);
            if (head.x == food.x && head.y == food.y) {
                score += 10;
                food = spawnFood(snake);
            } else {
                snake.pop_back();
            }
        }

        // --- Render ---
        window.clear(sf::Color(15,15,18));
        window.draw(borderRect);

        // Draw food
        cellRect.setFillColor(sf::Color(220,80,80));
        cellRect.setPosition(toPixel(food.x, food.y) + sf::Vector2f(1,1));
        window.draw(cellRect);

        // Draw snake
        bool first = true;
        for (auto& c : snake) {
            cellRect.setPosition(toPixel(c.x, c.y) + sf::Vector2f(1,1));
            cellRect.setFillColor(first ? sf::Color(90,200,90) : sf::Color(70,170,70));
            window.draw(cellRect);
            first = false;
        }

        // --- HUD ---
        if (!font.getInfo().family.empty()) {
            sf::Text text(font);
            text.setCharacterSize(20);
            text.setFillColor(sf::Color(200,200,200));
            text.setPosition(sf::Vector2f(static_cast<float>(border),
                                          static_cast<float>(border + rows * cellPx + 10)));
            text.setString("Score: " + std::to_string(score) +
                           "   [P]ause  [R]estart  [Esc]Quit");
            window.draw(text);

            sf::Text banner(font, "", 26);
            banner.setFillColor(sf::Color(230,230,230));
            banner.setPosition(sf::Vector2f(static_cast<float>(border + 10),
                                            static_cast<float>(border + 6)));

            if (!alive) {
                banner.setString("Game Over! Press R to restart");
                window.draw(banner);
            } else if (paused) {
                banner.setString("Paused");
                window.draw(banner);
            }
        }

        window.display();
    }

    return 0;
}
