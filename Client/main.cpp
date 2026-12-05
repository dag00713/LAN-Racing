#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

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

    // Создание UDP-сокета клиента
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
    serverAddress.sin_port = htons(8080);

    // Преобразование IP-адреса
    if (inet_pton(AF_INET, serverIP.c_str(),
        &serverAddress.sin_addr) != 1) {
        std::cout << "Invalid IP address" << std::endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Ограничиваем ожидание ответа пятью секундами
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
    std::cout << "Server port: 8080" << std::endl;

    // Сообщение для сервера
    const char message[] = "Hello from client!";

    // Отправляем сообщение серверу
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

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Sent: " << message << std::endl;

    // Буфер для получения ответа
    char buffer[1024];

    sockaddr_in senderAddress{};
    int senderAddressSize = sizeof(senderAddress);

    // Получаем ответ от сервера
    int bytesReceived = recvfrom(
        clientSocket,
        buffer,
        sizeof(buffer) - 1,
        0,
        reinterpret_cast<sockaddr*>(&senderAddress),
        &senderAddressSize
    );

    if (bytesReceived == SOCKET_ERROR) {
        std::cout << "Receive failed: "
            << WSAGetLastError() << std::endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Добавляем символ конца строки
    buffer[bytesReceived] = '\0';

    std::cout << "Received: " << buffer << std::endl;

    // Освобождаем ресурсы
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}