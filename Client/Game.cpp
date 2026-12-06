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

    // ==========================================
    // ФИЗИКА АВТОМОБИЛЯ
    // ==========================================

    // Текущая скорость
    float currentSpeed = 0.f;

    // Максимальная скорость
    const float maxSpeed = 240.f;

    // Разгон
    const float acceleration = 60.f;

    // Торможение
    const float braking = 100.f;

    // Естественное замедление
    const float friction = 20.f;

    // Скорость бокового перемещения
    const float steeringSpeed = 300.f;

    // Количество пикселей в одном метре
    const float pixelsPerMeter = 9.f;

    // Пройденное расстояние игрока в метрах
    double playerDistance = 0.0;

    // Пройденное расстояние соперника
    double enemyDistance = 0.0;

    // Скорость соперника
    float enemySpeed = 0.f;

    // Горизонтальная координата соперника
    float enemyX =
        (playerId == 1) ? 610.f : 350.f;

    // Вертикальная координата своей машины
    const float playerY = 550.f;

    // Получали ли мы данные соперника
    bool enemyReceived = false;

    // Смещение дорожной разметки
    float roadOffset = 0.f;

    // Расстояние между полосками разметки
    const float lineSpacing = 80.f;

    // Часы игрового цикла
    sf::Clock clock;

    // Часы отправки сетевых пакетов
    sf::Clock networkClock;

    // Интервал отправки пакетов
    const float networkInterval = 1.f / 30.f;

    // ==========================================
    // ОСНОВНОЙ ИГРОВОЙ ЦИКЛ
    // ==========================================

    while (window.isOpen()) {

        // Получаем время между кадрами
        float deltaTime = clock.restart().asSeconds();

        // Ограничиваем слишком большие скачки времени
        if (deltaTime > 0.05f) {
            deltaTime = 0.05f;
        }

        // Обрабатываем события окна
        while (const auto event = window.pollEvent()) {

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        if (!window.isOpen()) {
            break;
        }

        // ==========================================
        // УПРАВЛЕНИЕ АВТОМОБИЛЕМ
        // ==========================================

        float direction = 0.f;

        bool accelerating = false;
        bool brakingNow = false;

        // Управляем только в активном окне
        if (window.hasFocus()) {

            // Педаль газа
            accelerating =
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::W
                ) ||
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::Up
                );

            // Педаль тормоза
            brakingNow =
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::S
                ) ||
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::Down
                );

            // Поворот влево
            if (sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::A
            ) ||
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::Left
                )) {

                direction -= 1.f;
            }

            // Поворот вправо
            if (sf::Keyboard::isKeyPressed(
                sf::Keyboard::Key::D
            ) ||
                sf::Keyboard::isKeyPressed(
                    sf::Keyboard::Key::Right
                )) {

                direction += 1.f;
            }
        }

        // ==========================================
        // РАЗГОН И ТОРМОЖЕНИЕ
        // ==========================================

        // Сохраняем скорость до изменения
        float previousSpeed = currentSpeed;

        if (brakingNow) {

            currentSpeed -= braking * deltaTime;
        }
        else if (accelerating) {

            currentSpeed += acceleration * deltaTime;
        }
        else {

            currentSpeed -= friction * deltaTime;
        }

        // Ограничиваем скорость
        currentSpeed = std::clamp(
            currentSpeed,
            0.f,
            maxSpeed
        );

        // Относительная скорость автомобиля
        float speedRatio = currentSpeed / maxSpeed;

        // Перемещаем машину влево или вправо
        playerCar.move({
            direction * steeringSpeed *
            speedRatio * deltaTime,
            0.f
            });

        // Получаем координаты автомобиля
        sf::Vector2f position = playerCar.getPosition();

        // Ограничиваем движение границами дороги
        position.x = std::clamp(
            position.x,
            200.f,
            760.f
        );

        // Своя машина находится в нижней части окна
        position.y = playerY;

        playerCar.setPosition(position);

        // ==========================================
        // РАСЧЁТ ПРОЙДЕННОГО РАССТОЯНИЯ
        // ==========================================

        // Рассчитываем среднюю скорость за кадр
        double averageSpeed =
            (previousSpeed + currentSpeed) / 2.0;

        // Переводим километры в час в метры в секунду
        double speedMetersPerSecond =
            averageSpeed / 3.6;

        // Расстояние, пройденное за один кадр
        double frameDistance =
            speedMetersPerSecond * deltaTime;

        // Увеличиваем общую дистанцию
        playerDistance += frameDistance;

        // ==========================================
        // ДВИЖЕНИЕ ДОРОЖНОЙ РАЗМЕТКИ
        // ==========================================

        // Разметка зависит от пройденного расстояния
        roadOffset += static_cast<float>(
            frameDistance * pixelsPerMeter
            );

        // Обеспечиваем бесконечное движение разметки
        roadOffset = std::fmod(
            roadOffset,
            lineSpacing
        );

        // ==========================================
        // ОТПРАВКА ДАННЫХ НА СЕРВЕР
        // ==========================================

        if (networkClock.getElapsedTime().asSeconds()
            >= networkInterval) {

            // Формируем сообщение:
            // POS X Y SPEED DISTANCE
            std::string message =
                "POS " +
                std::to_string(position.x) + " " +
                std::to_string(position.y) + " " +
                std::to_string(currentSpeed) + " " +
                std::to_string(playerDistance);

            // Отправляем UDP-пакет серверу
            sendto(
                clientSocket,
                message.c_str(),
                static_cast<int>(message.size()),
                0,
                reinterpret_cast<const sockaddr*>(
                    &serverAddress
                    ),
                sizeof(serverAddress)
            );

            networkClock.restart();
        }

        // ==========================================
        // ПОЛУЧЕНИЕ ДАННЫХ СОПЕРНИКА
        // ==========================================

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
                reinterpret_cast<sockaddr*>(
                    &senderAddress
                    ),
                &senderSize
            );

            // Проверяем результат получения
            if (bytesReceived == SOCKET_ERROR) {

                int error = WSAGetLastError();

                // Если сообщений нет
                if (error == WSAEWOULDBLOCK) {
                    break;
                }

                std::cout << "Receive error: "
                    << error << std::endl;

                break;
            }

            // Проверяем адрес отправителя
            if (senderAddress.sin_addr.s_addr !=
                serverAddress.sin_addr.s_addr ||
                senderAddress.sin_port !=
                serverAddress.sin_port) {

                continue;
            }

            // Преобразуем пакет в строку
            std::string response(
                buffer,
                bytesReceived
            );

            // Проверяем команду POS
            if (response.rfind("POS ", 0) == 0) {

                std::istringstream stream(
                    response.substr(4)
                );

                int receivedId;

                float x;
                float y;
                float speed;

                double distance;

                // Получаем данные соперника
                if (stream >> receivedId >>
                    x >> y >> speed >> distance) {

                    // Проверяем корректность данных
                    if (receivedId == (3 - playerId) &&
                        std::isfinite(x) &&
                        std::isfinite(y) &&
                        std::isfinite(speed) &&
                        std::isfinite(distance) &&
                        x >= 200.f && x <= 760.f &&
                        y >= 0.f && y <= 620.f &&
                        speed >= 0.f &&
                        speed <= maxSpeed &&
                        distance >= enemyDistance) {

                        // Сохраняем состояние соперника
                        enemyX = x;
                        enemySpeed = speed;
                        enemyDistance = distance;

                        enemyReceived = true;
                    }
                }
            }
        }

        // ==========================================
        // РАСЧЁТ ПОЛОЖЕНИЯ СОПЕРНИКА
        // ==========================================

        // Разница пройденных расстояний
        double distanceDifference =
            enemyDistance - playerDistance;

        // Координата соперника относительно игрока
        double enemyY =
            playerY -
            distanceDifference * pixelsPerMeter;

        // Определяем, находится ли соперник на экране
        bool enemyVisible =
            enemyY > -80.0 &&
            enemyY < 700.0;

        // Обновляем положение соперника
        if (enemyVisible) {

            enemyCar.setPosition({
                enemyX,
                static_cast<float>(enemyY)
                });
        }

        // ==========================================
        // ОПРЕДЕЛЕНИЕ ЛИДЕРА ГОНКИ
        // ==========================================

        std::string racePosition;

        if (!enemyReceived) {

            racePosition = "Waiting for opponent";
        }
        else if (std::abs(distanceDifference) < 0.5) {

            racePosition = "Tie";
        }
        else if (playerDistance > enemyDistance) {

            racePosition = "Leading";
        }
        else {

            racePosition = "Behind";
        }

        // ==========================================
        // ОТРИСОВКА ИГРОВОГО ОКНА
        // ==========================================

        // Очищаем экран
        window.clear(sf::Color(40, 120, 40));

        // Рисуем дорогу
        window.draw(road);

        // Рисуем движущуюся дорожную разметку
        for (float y = -lineSpacing;
            y < 700.f;
            y += lineSpacing) {

            sf::RectangleShape line({ 6.f, 40.f });

            line.setFillColor(sf::Color::White);

            line.setPosition({
                497.f,
                y + roadOffset
                });

            window.draw(line);
        }

        // Рисуем машину соперника, если она видна
        if (enemyVisible) {
            window.draw(enemyCar);
        }

        // Рисуем собственную машину
        window.draw(playerCar);

        // ==========================================
        // ИНФОРМАЦИЯ О ГОНКЕ
        // ==========================================

        window.setTitle(
            "LAN Racing - Player " +
            std::to_string(playerId) +

            " | Speed: " +
            std::to_string(
                static_cast<int>(currentSpeed)
            ) +

            " km/h | Distance: " +
            std::to_string(
                static_cast<long long>(playerDistance)
            ) +

            " m | Enemy: " +
            std::to_string(
                static_cast<int>(enemySpeed)
            ) +

            " km/h | " +
            racePosition
        );

        // Показываем готовый кадр
        window.display();
    }
}