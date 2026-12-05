#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

const int PORT = 8080;

int main() {
    // Ввод IP-адреса сервера
    std::string serverIP;

    std::cout << "Enter server IP: ";
    std::cin >> serverIP;

    // Инициализация Winsock
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << "WSAStartup failed" << std::endl;
        return 1;
    }

    // Создание UDP-сокета
    SOCKET clientSocket = socket(
        AF_INET, SOCK_DGRAM, IPPROTO_UDP
    );

    if (clientSocket == INVALID_SOCKET) {
        std::cout << "Socket creation failed" << std::endl;
        WSACleanup();
        return 1;
    }

    // Настройка адреса сервера
    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(
        AF_INET,
        serverIP.c_str(),
        &serverAddress.sin_addr
    ) != 1) {

        std::cout << "Invalid IP address" << std::endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Время ожидания ответа — 5 секунд
    DWORD timeout = 5000;

    if (setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        reinterpret_cast<const char*>(&timeout),
        sizeof(timeout)
    ) == SOCKET_ERROR) {

        std::cout << "Timeout setup failed" << std::endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "LAN Racing Client started" << std::endl;
    std::cout << "Server IP: " << serverIP << std::endl;

    // Запрос на регистрацию игрока
    const char message[] = "JOIN";

    int playerId = 0;
    bool gameStarted = false;
    bool waiting = false;
    bool failed = false;

    char buffer[1024];

    // Цикл регистрации и ожидания начала игры
    while (!gameStarted) {

        // Отправляем запрос JOIN
        int bytesSent = sendto(
            clientSocket,
            message,
            sizeof(message) - 1,
            0,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)
        );

        if (bytesSent == SOCKET_ERROR) {
            std::cout << "Send failed: "
                << WSAGetLastError() << std::endl;
            failed = true;
            break;
        }

        // Получаем сообщения от сервера
        while (!gameStarted) {
            sockaddr_in senderAddress{};
            int senderAddressSize = sizeof(senderAddress);

            int bytesReceived = recvfrom(
                clientSocket,
                buffer,
                sizeof(buffer) - 1,
                0,
                reinterpret_cast<sockaddr*>(&senderAddress),
                &senderAddressSize
            );

            if (bytesReceived == SOCKET_ERROR) {
                int error = WSAGetLastError();

                // Если ответ потерялся, повторяем JOIN
                if (error == WSAETIMEDOUT) {
                    break;
                }

                std::cout << "Receive failed: "
                    << error << std::endl;

                failed = true;
                break;
            }

            // Проверяем адрес отправителя
            if (senderAddress.sin_addr.s_addr !=
                serverAddress.sin_addr.s_addr ||
                senderAddress.sin_port !=
                serverAddress.sin_port) {

                continue;
            }

            // Преобразуем полученные данные в строку
            std::string response(buffer, bytesReceived);

            // Получаем номер игрока
            if (response == "PLAYER_ID:1") {
                if (playerId == 0) {
                    playerId = 1;

                    std::cout << "You are Player 1"
                        << std::endl;
                }
            }
            else if (response == "PLAYER_ID:2") {
                if (playerId == 0) {
                    playerId = 2;

                    std::cout << "You are Player 2"
                        << std::endl;
                }
            }

            // Ожидаем второго игрока
            else if (response == "WAIT") {
                if (!waiting) {
                    std::cout
                        << "Waiting for second player..."
                        << std::endl;

                    waiting = true;
                }
            }

            // Начинаем игру
            else if (response == "START") {
                if (playerId != 0) {
                    std::cout << "Game started!"
                        << std::endl;

                    std::cout << "GO!" << std::endl;

                    gameStarted = true;
                }
            }

            // Проверяем наличие свободных мест
            else if (response == "FULL") {
                std::cout << "Server is full!"
                    << std::endl;

                failed = true;
                break;
            }
        }

        if (failed) {
            break;
        }
    }

    // Пока оставляем игрока в игре
    if (gameStarted) {
        std::cout << "Press Enter to exit..."
            << std::endl;

        std::cin.ignore(10000, '\n');
        std::cin.get();
    }

    // Освобождение сетевых ресурсов
    closesocket(clientSocket);
    WSACleanup();

    return failed ? 1 : 0;
}