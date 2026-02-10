#include "raknet_handlers.h"
#include "raknet_internal.h"
#include "raknet_platform.h"

#ifdef _WIN32
    #include <winsock2.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
#endif

void handler_open_connection_request1(RakNetServer* server, OpenConnectionRequest1* packet, struct sockaddr_in* from) {
    if (!server || !packet || !from) return;
    
    OpenConnectionReply1* reply = open_connection_reply1_create(
        server->advertisement.server_guid,
        0,
        packet->mtu_size
    );
    
    if (reply) {
        uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
        size_t size;
        
        if (open_connection_reply1_encode(reply, buffer, &size) == 0) {
            sendto(server->socket_fd, (const char*)buffer, size, 0,
                   (struct sockaddr*)from, sizeof(*from));
        }
        
        open_connection_reply1_destroy(reply);
    }
}