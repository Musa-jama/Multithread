#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PORT "8080"
#define SERVER "127.0.0.1"
#define NUM_REQUESTS 5

DWORD WINAPI make_request(LPVOID arg) {
    int id = *(int*)arg;
    free(arg);

    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(SERVER, PORT, &hints, &res) != 0) return 0;
    SOCKET sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

    printf("[Request %d] Connecting to server...\n", id);
    if (connect(sock, res->ai_addr, (int)res->ai_addrlen) == SOCKET_ERROR) {
        printf("[Request %d] Connection failed.\n", id);
        freeaddrinfo(res);
        closesocket(sock);
        return 0;
    }

    printf("[Request %d] Connected! Waiting for response...\n", id);
    
    char buffer[1024];
    int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (bytes > 0) {
        printf("[Request %d] Server response received!\n", id);
    }

    closesocket(sock);
    freeaddrinfo(res);
    return 0;
}

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    HANDLE threads[NUM_REQUESTS];
    time_t total_start, total_end;
    
    printf("Starting %d PARALLEL requests to test server concurrency...\n", NUM_REQUESTS);
    time(&total_start);

    for (int i = 0; i < NUM_REQUESTS; i++) {
        int* id = malloc(sizeof(int));
        *id = i + 1;
        threads[i] = CreateThread(NULL, 0, make_request, id, 0, NULL);
    }

    for (int i = 0; i < NUM_REQUESTS; i++) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }

    time(&total_end);
    double total_elapsed = difftime(total_end, total_start);
    printf("\n>>> TOTAL ELAPSED TIME FOR ALL REQUESTS: %.2f seconds <<<\n", total_elapsed);

    WSACleanup();
    return 0;
}
