#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>

// Подключаем библиотеку Winsock
#pragma comment(lib, "ws2_32.lib")

int main() {
    // Инициализация сетевой библиотеки Windows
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
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    // Привязка сокета к адресу и порту
    if (bind(serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)) == SOCKET_ERROR) {

        std::cout << "Bind failed: "
            << WSAGetLastError() << std::endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "LAN Racing Server started" << std::endl;
    std::cout << "Port: 8080" << std::endl;
    std::cout << "Waiting for clients..." << std::endl;

    // Буфер для получения сообщений
    char buffer[1024];

    // Адрес клиента
    sockaddr_in clientAddress{};
    int clientAddressSize = sizeof(clientAddress);

    // Основной цикл работы сервера
    while (true) {
        clientAddressSize = sizeof(clientAddress);

        // Получаем сообщение от клиента
        int bytesReceived = recvfrom(
            serverSocket,
            buffer,
            sizeof(buffer) - 1,
            0,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressSize
        );

        // Проверяем результат получения данных
        if (bytesReceived == SOCKET_ERROR) {
            std::cout << "Receive error: "
                << WSAGetLastError() << std::endl;
            break;
        }

        // Добавляем символ конца строки
        buffer[bytesReceived] = '\0';

        // Выводим полученное сообщение
        std::cout << "Received: "
            << buffer << std::endl;

        // Формируем ответ клиенту
        const char response[] = "Welcome to LAN Racing!";

        // Отправляем ответ
        int bytesSent = sendto(
            serverSocket,
            response,
            sizeof(response) - 1,
            0,
            reinterpret_cast<sockaddr*>(&clientAddress),
            clientAddressSize
        );

        if (bytesSent == SOCKET_ERROR) {
            std::cout << "Send error: "
                << WSAGetLastError() << std::endl;
            continue;
        }

        std::cout << "Response sent" << std::endl;
    }

    // Освобождаем сетевые ресурсы
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}