#include "Game.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "winmm.lib")

void runGame(int playerId) {

    // Создаём игровое окно
    sf::RenderWindow window(
        sf::VideoMode({ 1000, 700 }),
        "LAN Racing - Player " + std::to_string(playerId)
    );

    // Ограничиваем частоту кадров
    window.setFramerateLimit(60);

    // Создаём дорогу
    sf::RectangleShape road({ 600.f, 700.f });
    road.setPosition({ 200.f, 0.f });
    road.setFillColor(sf::Color(65, 65, 65));

    // Создаём первую машину
    sf::RectangleShape car1({ 40.f, 80.f });
    car1.setFillColor(sf::Color::Blue);
    car1.setPosition({ 350.f, 550.f });

    // Создаём вторую машину
    sf::RectangleShape car2({ 40.f, 80.f });
    car2.setFillColor(sf::Color::Red);
    car2.setPosition({ 610.f, 550.f });

    // Определяем машину текущего игрока
    sf::RectangleShape& playerCar =
        (playerId == 1) ? car1 : car2;

    // Скорость машины в пикселях в секунду
    const float speed = 300.f;

    // Часы для измерения времени между кадрами
    sf::Clock clock;

    // Основной игровой цикл
    while (window.isOpen()) {

        // Получаем время между кадрами
        float deltaTime = clock.restart().asSeconds();

        // Обрабатываем события окна
        while (const auto event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        if (!window.isOpen()) {
            break;
        }

        // Вектор направления движения
        sf::Vector2f direction(0.f, 0.f);

        // Управляем машиной только в активном окне
        if (window.hasFocus()) {

            // Движение вперёд
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {

                direction.y -= 1.f;
            }

            // Движение назад
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {

                direction.y += 1.f;
            }

            // Движение влево
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {

                direction.x -= 1.f;
            }

            // Движение вправо
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {

                direction.x += 1.f;
            }
        }

        // Вычисляем длину вектора направления
        float length = std::sqrt(
            direction.x * direction.x +
            direction.y * direction.y
        );

        // Нормализуем направление движения
        if (length > 0.f) {
            direction.x /= length;
            direction.y /= length;
        }

        // Перемещаем машину
        playerCar.move({
            direction.x * speed * deltaTime,
            direction.y * speed * deltaTime
            });

        // Получаем текущие координаты машины
        sf::Vector2f position = playerCar.getPosition();

        // Ограничиваем движение границами дороги
        position.x = std::clamp(position.x, 200.f, 760.f);
        position.y = std::clamp(position.y, 0.f, 620.f);

        // Устанавливаем новые координаты
        playerCar.setPosition(position);

        // Очищаем экран и рисуем траву
        window.clear(sf::Color(40, 120, 40));

        // Рисуем дорогу
        window.draw(road);

        // Рисуем дорожную разметку
        for (int y = 0; y < 700; y += 80) {

            sf::RectangleShape line({ 6.f, 40.f });
            line.setFillColor(sf::Color::White);
            line.setPosition({ 497.f, static_cast<float>(y) });

            window.draw(line);
        }

        // Рисуем автомобили
        window.draw(car1);
        window.draw(car2);

        // Показываем готовый кадр
        window.display();
    }
}