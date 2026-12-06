#pragma once

#include <winsock2.h>

// Функция запуска игры
void runGame(
    int playerId,
    SOCKET clientSocket,
    const sockaddr_in& serverAddress
);