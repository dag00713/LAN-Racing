#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

// Максимальное количество игроков
const int MAX_PLAYERS = 2;

// Порт сервера
const int PORT = 8080;

// Структура для хранения информации об игроке
struct Player {
    int id;
    sockaddr_in address;
    bool connected;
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
bool sendMessage(SOCKET serverSocket,
    const sockaddr_in& address,
    const std::string& message) {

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
        AF_INET, SOCK_DGRAM, IPPROTO_UDP
    );

    if (serverSocket == INVALID_SOCKET) {
        std::cout << "Socket creation failed" << std::endl;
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

    std::cout << "LAN Racing Server started" << std::endl;
    std::cout << "Port: " << PORT << std::endl;
    std::cout << "Waiting for players..." << std::endl;

    char buffer[1024];

    // Основной цикл работы сервера
    while (true) {
        sockaddr_in clientAddress{};
        int clientAddressSize = sizeof(clientAddress);

        // Получаем сообщение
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

        // Обрабатываем запрос на регистрацию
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

            int playerId = players[playerCount].id;

            playerCount++;

            // Выводим информацию об игроке
            char clientIP[INET_ADDRSTRLEN]{};

            inet_ntop(
                AF_INET,
                &clientAddress.sin_addr,
                clientIP,
                sizeof(clientIP)
            );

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

            // Проверяем, собрались ли оба игрока
            if (playerCount == MAX_PLAYERS) {
                std::cout << "All players connected!"
                    << std::endl;

                // Отправляем команду START обоим игрокам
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
        else {
            // Обработка неизвестной команды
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