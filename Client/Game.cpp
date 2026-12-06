#include "Game.h"
#include <SFML/Graphics.hpp>
#include <string>
#pragma comment(lib, "winmm.lib")

void runGame(int playerId) {
    // Создаём игровое окно размером 1000 на 700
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

    // Основной игровой цикл
    while (window.isOpen()) {

        // Обрабатываем события окна
        while (const auto event = window.pollEvent()) {

            // Закрытие окна
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        if (!window.isOpen()) {
            break;
        }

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