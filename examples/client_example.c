#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "raknet.h"

#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#define sleep(x) Sleep((x) * 1000)
#define usleep(x) Sleep((x) / 1000)
#endif

static volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

int main(int argc, char* argv[]) {
    const char* host = "127.0.0.1";
    uint16_t port = 19132;
    
    if (argc > 1) {
        host = argv[1];
    }
    if (argc > 2) {
        port = (uint16_t)atoi(argv[2]);
    }
    
    signal(SIGINT, signal_handler);
    
    printf("Connecting to %s:%d...\n", host, port);
    
    RakNetClient* client = raknet_client_create();
    if (!client) {
        fprintf(stderr, "Failed to create client\n");
        return 1;
    }
    
    if (raknet_client_connect(client, host, port) < 0) {
        fprintf(stderr, "Failed to connect to server\n");
        raknet_client_destroy(client);
        return 1;
    }
    
    printf("Connected successfully!\n");
    
    while (running && raknet_client_is_connected(client)) {
        RakNetPacket* packet = raknet_client_receive(client);
        if (packet) {
            printf("Received: %.*s\n", (int)packet->size, packet->data);
            raknet_packet_destroy(packet);
        }
        
        if (!raknet_client_is_connected(client)) {
            printf("Disconnected from server\n");
            break;
        }
    }
    
    printf("\nDisconnecting...\n");
    raknet_client_destroy(client);

    return 0;
}
