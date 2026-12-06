#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

// Максимальное количество игроков
const int MAX_PLAYERS = 2;

// Порт сервера
const int PORT = 8080;

// Максимальная скорость автомобиля
const float MAX_SPEED = 240.f;

// Структура для хранения информации об игроке
struct Player {
    int id;
    sockaddr_in address;
    bool connected;

    // Координаты автомобиля
    float x;
    float y;

    // Текущая скорость
    float speed;

    // Пройденное расстояние в метрах
    double distance;
};

// Массив игроков
Player players[MAX_PLAYERS]{};

// Количество зарегистрированных игроков
int playerCount = 0;

// Поиск игрока по IP-адресу и порту
int findPlayer(const sockaddr_in& address) {

    for (int i = 0; i < playerCount; i++) {

        if (players[i].address.sin_addr.s_addr ==
            address.sin_addr.s_addr &&
            players[i].address.sin_port ==
            address.sin_port) {

            return i;
        }
    }

    return -1;
}

// Функция отправки сообщения клиенту
bool sendMessage(
    SOCKET serverSocket,
    const sockaddr_in& address,
    const std::string& message
) {

    int result = sendto(
        serverSocket,
        message.c_str(),
        static_cast<int>(message.size()),
        0,
        reinterpret_cast<const sockaddr*>(&address),
        sizeof(address)
    );

    if (result == SOCKET_ERROR) {

        std::cout << "Send error: "
            << WSAGetLastError() << std::endl;

        return false;
    }

    return true;
}

int main() {

    // Инициализация Winsock
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {

        std::cout << "WSAStartup failed" << std::endl;

        return 1;
    }

    // Создание UDP-сокета
    SOCKET serverSocket = socket(
        AF_INET,
        SOCK_DGRAM,
        IPPROTO_UDP
    );

    if (serverSocket == INVALID_SOCKET) {

        std::cout << "Socket creation failed"
            << std::endl;

        WSACleanup();

        return 1;
    }

    // Настройка адреса сервера
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Привязка сокета
    if (bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)
    ) == SOCKET_ERROR) {

        std::cout << "Bind failed: "
            << WSAGetLastError() << std::endl;

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    std::cout << "LAN Racing Server started"
        << std::endl;

    std::cout << "Port: " << PORT << std::endl;

    std::cout << "Waiting for players..."
        << std::endl;

    char buffer[1024];

    // Основной цикл работы сервера
    while (true) {

        sockaddr_in clientAddress{};

        int clientAddressSize = sizeof(clientAddress);

        // Получаем сообщение от клиента
        int bytesReceived = recvfrom(
            serverSocket,
            buffer,
            sizeof(buffer) - 1,
            0,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressSize
        );

        if (bytesReceived == SOCKET_ERROR) {

            std::cout << "Receive error: "
                << WSAGetLastError() << std::endl;

            break;
        }

        // Преобразуем полученные данные в строку
        buffer[bytesReceived] = '\0';

        std::string message(buffer, bytesReceived);

        // ==========================================
        // РЕГИСТРАЦИЯ ИГРОКОВ
        // ==========================================

        if (message == "JOIN") {

            // Проверяем, зарегистрирован ли игрок
            int index = findPlayer(clientAddress);

            if (index != -1) {

                sendMessage(
                    serverSocket,
                    clientAddress,
                    "PLAYER_ID:" +
                    std::to_string(players[index].id)
                );

                sendMessage(
                    serverSocket,
                    clientAddress,
                    playerCount == MAX_PLAYERS
                    ? "START" : "WAIT"
                );

                continue;
            }

            // Проверяем наличие свободных мест
            if (playerCount >= MAX_PLAYERS) {

                sendMessage(
                    serverSocket,
                    clientAddress,
                    "FULL"
                );

                continue;
            }

            // Регистрируем нового игрока
            players[playerCount].id = playerCount + 1;

            players[playerCount].address = clientAddress;

            players[playerCount].connected = true;

            // Начальные координаты автомобиля
            players[playerCount].x =
                (playerCount == 0) ? 350.f : 610.f;

            players[playerCount].y = 550.f;

            // Начальная скорость и дистанция
            players[playerCount].speed = 0.f;

            players[playerCount].distance = 0.0;

            int playerId = players[playerCount].id;

            playerCount++;

            // Получаем IP-адрес клиента
            char clientIP[INET_ADDRSTRLEN]{};

            inet_ntop(
                AF_INET,
                &clientAddress.sin_addr,
                clientIP,
                sizeof(clientIP)
            );

            // Выводим информацию о подключении
            std::cout << "Player " << playerId
                << " joined" << std::endl;

            std::cout << "IP: " << clientIP
                << std::endl;

            std::cout << "Port: "
                << ntohs(clientAddress.sin_port)
                << std::endl;

            std::cout << "Players: "
                << playerCount << "/"
                << MAX_PLAYERS << std::endl;

            // Отправляем игроку его номер
            sendMessage(
                serverSocket,
                clientAddress,
                "PLAYER_ID:" + std::to_string(playerId)
            );

            // Проверяем подключение обоих игроков
            if (playerCount == MAX_PLAYERS) {

                std::cout << "All players connected!"
                    << std::endl;

                // Отправляем команду START
                for (int i = 0; i < playerCount; i++) {

                    sendMessage(
                        serverSocket,
                        players[i].address,
                        "START"
                    );
                }

                std::cout << "Game started!"
                    << std::endl;
            }

            else {

                sendMessage(
                    serverSocket,
                    clientAddress,
                    "WAIT"
                );
            }
        }

        // ==========================================
        // ОБРАБОТКА СОСТОЯНИЯ АВТОМОБИЛЯ
        // ==========================================

        else if (message.rfind("POS ", 0) == 0) {

            // Определяем отправителя сообщения
            int index = findPlayer(clientAddress);

            // Проверяем регистрацию игрока
            if (index == -1 || playerCount != MAX_PLAYERS) {

                continue;
            }

            // Создаём поток для чтения сообщения
            std::istringstream stream(message.substr(4));

            float x;
            float y;
            float speed;
            double distance;

            // Получаем координаты, скорость и дистанцию
            if (!(stream >> x >> y >> speed >> distance)) {

                continue;
            }

            // Проверяем корректность полученных чисел
            if (!std::isfinite(x) ||
                !std::isfinite(y) ||
                !std::isfinite(speed) ||
                !std::isfinite(distance)) {

                continue;
            }

            // Проверяем границы координат
            if (x < 200.f || x > 760.f ||
                y < 0.f || y > 620.f) {

                continue;
            }

            // Проверяем скорость автомобиля
            if (speed < 0.f || speed > MAX_SPEED) {

                continue;
            }

            // Проверяем пройденное расстояние
            if (distance < 0.0) {

                continue;
            }

            // Игнорируем устаревшие пакеты
            if (distance < players[index].distance) {

                continue;
            }

            // Сохраняем новое состояние автомобиля
            players[index].x = x;
            players[index].y = y;
            players[index].speed = speed;
            players[index].distance = distance;

            // Формируем сообщение для второго игрока
            std::string positionMessage =
                "POS " +
                std::to_string(players[index].id) + " " +
                std::to_string(x) + " " +
                std::to_string(y) + " " +
                std::to_string(speed) + " " +
                std::to_string(distance);

            // Передаём состояние автомобиля сопернику
            for (int i = 0; i < playerCount; i++) {

                if (i != index) {

                    sendMessage(
                        serverSocket,
                        players[i].address,
                        positionMessage
                    );
                }
            }
        }

        // ==========================================
        // НЕИЗВЕСТНЫЕ КОМАНДЫ
        // ==========================================

        else {

            sendMessage(
                serverSocket,
                clientAddress,
                "UNKNOWN_COMMAND"
            );
        }
    }

    // Освобождение сетевых ресурсов
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}