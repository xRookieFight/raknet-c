#include "raknet_handlers.h"
#include "raknet_internal.h"
#include "raknet_platform.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
#endif

void handler_unconnected_ping(RakNetServer* server, UnconnectedPing* packet, struct sockaddr_in* from) {
    if (!server || !packet || !from) return;
    
    pthread_mutex_lock(&server->ad_mutex);
    
    if (!server->has_advertisement) {
        pthread_mutex_unlock(&server->ad_mutex);
        return;
    }
    
    char motd_string[1024];
    snprintf(motd_string, sizeof(motd_string),
             "MCPE;%s;%d;%s;%d;%d;%llu;%s;%s;%d;%u;%u;",
             server->advertisement.motd_line1,
             server->advertisement.protocol_version,
             server->advertisement.version_name,
             server->client_count,
             server->advertisement.max_players,
             (unsigned long long)server->advertisement.server_guid,
             server->advertisement.motd_line2,
             server->advertisement.game_mode,
             server->advertisement.game_mode_numeric,
             (unsigned int)server->advertisement.port_v4,
             (unsigned int)server->advertisement.port_v6);
    
    UnconnectedPong* pong = unconnected_pong_create(
        packet->time,
        server->advertisement.server_guid,
        motd_string
    );
    
    if (pong) {
        uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
        size_t size;
        
        if (unconnected_pong_encode(pong, buffer, &size) == 0) {
            sendto(server->socket_fd, (const char*)buffer, size, 0,
                   (struct sockaddr*)from, sizeof(*from));
        }
        
        unconnected_pong_destroy(pong);
    }
    
    pthread_mutex_unlock(&server->ad_mutex);
}