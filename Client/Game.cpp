#include "Game.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iostream>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "ws2_32.lib")

void runGame(
    int playerId,
    SOCKET clientSocket,
    const sockaddr_in& serverAddress
) {

    // Переводим сокет в неблокирующий режим
    u_long mode = 1;

    if (ioctlsocket(clientSocket, FIONBIO, &mode) == SOCKET_ERROR) {
        std::cout << "Socket error: "
            << WSAGetLastError() << std::endl;
        return;
    }

    // Создаём игровое окно
    sf::RenderWindow window(
        sf::VideoMode({ 1000, 700 }),
        "LAN Racing - Player " + std::to_string(playerId)
    );

    window.setFramerateLimit(60);

    // Создаём дорогу
    sf::RectangleShape road({ 600.f, 700.f });
    road.setPosition({ 200.f, 0.f });
    road.setFillColor(sf::Color(65, 65, 65));

    // Создаём синюю машину
    sf::RectangleShape car1({ 40.f, 80.f });
    car1.setFillColor(sf::Color::Blue);
    car1.setPosition({ 350.f, 550.f });

    // Создаём красную машину
    sf::RectangleShape car2({ 40.f, 80.f });
    car2.setFillColor(sf::Color::Red);
    car2.setPosition({ 610.f, 550.f });

    // Машина текущего игрока
    sf::RectangleShape& playerCar =
        (playerId == 1) ? car1 : car2;

    // Машина соперника
    sf::RectangleShape& enemyCar =
        (playerId == 1) ? car2 : car1;

    const float speed = 300.f;
    // Скорость движения дорожной разметки
    const float roadSpeed = 400.f;

    // Смещение дорожной разметки
    float roadOffset = 0.f;

    // Расстояние между элементами разметки
    const float lineSpacing = 80.f;

    // Часы для движения автомобиля
    sf::Clock clock;

    // Часы для отправки сетевых сообщений
    sf::Clock networkClock;

    // Отправляем координаты 30 раз в секунду
    const float networkInterval = 1.f / 30.f;

    // Основной игровой цикл
    while (window.isOpen()) {

        float deltaTime = clock.restart().asSeconds();

        // Перемещаем дорожную разметку вниз
        roadOffset += roadSpeed * deltaTime;

        // Возвращаем смещение в диапазон от 0 до 80
        roadOffset = std::fmod(roadOffset, lineSpacing);

        // Обрабатываем события окна
        while (const auto event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        if (!window.isOpen()) {
            break;
        }

        // Направление движения машины
        sf::Vector2f direction(0.f, 0.f);

        // Управление только в активном окне
        if (window.hasFocus()) {

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {

                direction.y -= 1.f;
            }

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {

                direction.y += 1.f;
            }

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {

                direction.x -= 1.f;
            }

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
                sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {

                direction.x += 1.f;
            }
        }

        // Нормализуем направление движения
        float length = std::sqrt(
            direction.x * direction.x +
            direction.y * direction.y
        );

        if (length > 0.f) {
            direction.x /= length;
            direction.y /= length;
        }

        // Перемещаем свою машину
        playerCar.move({
            direction.x * speed * deltaTime,
            direction.y * speed * deltaTime
            });

        // Получаем координаты своей машины
        sf::Vector2f position = playerCar.getPosition();

        // Ограничиваем движение границами дороги
        position.x = std::clamp(position.x, 200.f, 760.f);
        position.y = std::clamp(position.y, 0.f, 620.f);

        playerCar.setPosition(position);

        // ==========================================
        // ОТПРАВКА КООРДИНАТ НА СЕРВЕР
        // ==========================================

        if (networkClock.getElapsedTime().asSeconds()
            >= networkInterval) {

            // Формируем сообщение с координатами
            std::string message =
                "POS " +
                std::to_string(position.x) + " " +
                std::to_string(position.y);

            // Отправляем UDP-пакет серверу
            sendto(
                clientSocket,
                message.c_str(),
                static_cast<int>(message.size()),
                0,
                reinterpret_cast<const sockaddr*>(&serverAddress),
                sizeof(serverAddress)
            );

            // Перезапускаем сетевой таймер
            networkClock.restart();
        }

        // ==========================================
        // ПОЛУЧЕНИЕ КООРДИНАТ СОПЕРНИКА
        // ==========================================

        // Обрабатываем до 64 сообщений за один кадр
        for (int i = 0; i < 64; i++) {

            char buffer[1024];

            sockaddr_in senderAddress{};
            int senderSize = sizeof(senderAddress);

            // Получаем UDP-пакет
            int bytesReceived = recvfrom(
                clientSocket,
                buffer,
                sizeof(buffer),
                0,
                reinterpret_cast<sockaddr*>(&senderAddress),
                &senderSize
            );

            // Проверяем результат получения
            if (bytesReceived == SOCKET_ERROR) {

                int error = WSAGetLastError();

                // Если сообщений нет, продолжаем игру
                if (error == WSAEWOULDBLOCK) {
                    break;
                }

                // Обрабатываем другие сетевые ошибки
                std::cout << "Receive error: "
                    << error << std::endl;

                break;
            }

            // Проверяем, что сообщение пришло от сервера
            if (senderAddress.sin_addr.s_addr !=
                serverAddress.sin_addr.s_addr ||
                senderAddress.sin_port !=
                serverAddress.sin_port) {

                continue;
            }

            // Преобразуем полученные данные в строку
            std::string response(buffer, bytesReceived);

            // Проверяем команду POS
            if (response.rfind("POS ", 0) == 0) {

                std::istringstream stream(response.substr(4));

                int receivedId;
                float x;
                float y;

                // Извлекаем номер игрока и координаты
                if (stream >> receivedId >> x >> y) {

                    // Проверяем номер игрока и координаты
                    if (receivedId == (3 - playerId) &&
                        std::isfinite(x) &&
                        std::isfinite(y) &&
                        x >= 200.f && x <= 760.f &&
                        y >= 0.f && y <= 620.f) {

                        // Обновляем положение соперника
                        enemyCar.setPosition({ x, y });
                    }
                }
            }
        }

        // ==========================================
        // ОТРИСОВКА ИГРОВОГО ОКНА
        // ==========================================

        window.clear(sf::Color(40, 120, 40));

        // Рисуем дорогу
        window.draw(road);

        // Рисуем движущуюся дорожную разметку
        for (float y = -lineSpacing; y < 700.f; y += lineSpacing) {

            sf::RectangleShape line({ 6.f, 40.f });

            line.setFillColor(sf::Color::White);

            // Учитываем смещение дорожной разметки
            line.setPosition({
                497.f,
                y + roadOffset
                });

            window.draw(line);
        }

        // Рисуем обе машины
        window.draw(car1);
        window.draw(car2);

        // Показываем готовый кадр
        window.display();
    }
}