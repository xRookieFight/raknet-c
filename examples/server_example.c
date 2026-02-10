#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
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
    (void)sig;
    running = 0;
}

int main(int argc, char* argv[]) {
    uint16_t port = 19132;

    if (argc > 1) {
        port = (uint16_t)atoi(argv[1]);
    }

    signal(SIGINT, signal_handler);

    printf("Starting server on port %d...\n", port);

    RakNetServer* server = raknet_server_create(port, 20);
    if (!server) {
        fprintf(stderr, "Failed to create server\n");
        return 1;
    }

    // RakNet advertisement
    // Shows in motd, query etc.
    // For more information: https://wiki.bedrock.dev/servers/raknet#unconnected-pongs

    RakNetAdvertisement ad = {0};

    strncpy(ad.motd_line1, "raknet-c", sizeof(ad.motd_line1) - 1);
    strncpy(ad.motd_line2, "xrookiefight.com", sizeof(ad.motd_line2) - 1);
    ad.protocol_version = 898;
    strncpy(ad.version_name, "1.21.130", sizeof(ad.version_name) - 1);
    ad.player_count = 0;
    ad.max_players = 20;
    ad.server_guid = (uint64_t)time(NULL) * 1000000;
    strncpy(ad.game_mode, "Survival", sizeof(ad.game_mode) - 1);
    ad.game_mode_numeric = 1;
    ad.port_v4 = port;
    ad.port_v6 = port;

    raknet_server_set_advertisement(server, &ad);

    if (raknet_server_start(server) < 0) {
        fprintf(stderr, "Failed to start server\n");
        raknet_server_destroy(server);
        return 1;
    }

    printf("Server started!\n");
    printf("Press Ctrl+C to stop.\n");

    while (running) {
        RakNetPacket* packet = raknet_server_receive(server);
        if (packet) {
            printf("Received from client %d: %.*s\n",
                   packet->client_id, (int)packet->size, packet->data);
            raknet_packet_destroy(packet);
        }

        uint32_t client_count = raknet_server_get_client_count(server);
        if (ad.player_count != (int32_t)client_count) {
            ad.player_count = client_count;
            raknet_server_set_advertisement(server, &ad);
        }

        usleep(10000);
    }

    printf("\nShutting down server...\n");
    raknet_server_destroy(server);

    return 0;
}