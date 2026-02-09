#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raknet.h"

int main(int argc, char* argv[]) {
    const char* host = "127.0.0.1";
    uint16_t port = 19132;
    
    if (argc > 1) {
        host = argv[1];
    }
    if (argc > 2) {
        port = (uint16_t)atoi(argv[2]);
    }
    
    printf("Pinging RakNet server at %s:%d...\n", host, port);
    
    RakNetAdvertisement ad;
    memset(&ad, 0, sizeof(ad));
    
    if (raknet_client_ping_server(host, port, &ad) == 0) {
        printf("=====================================\n");
        printf("MOTD: %s\n", ad.motd_line1);
        printf("Sub MOTD:   %s\n", ad.motd_line2);
        printf("Software:   %s\n", ad.version_name);
        printf("Players:    %d/%d\n", ad.player_count, ad.max_players);
        printf("IPV4 Port:  %d\n", ad.port_v4);
        printf("=====================================\n");
    } else {
        printf("Failed to ping server (timeout or no response)\n");
        return 1;
    }
    
    return 0;
}