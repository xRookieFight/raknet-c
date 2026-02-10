#include "raknet_handlers.h"
#include "raknet_internal.h"
#include "raknet_platform.h"

#ifdef _WIN32
    #include <winsock2.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
#endif

void handler_open_connection_request2(RakNetServer* server, OpenConnectionRequest2* packet, struct sockaddr_in* from) {
    if (!server || !packet || !from) return;

    OpenConnectionReply2* reply = open_connection_reply2_create(
        server->advertisement.server_guid,
        from->sin_addr.s_addr,
        from->sin_port,
        packet->mtu_size,
        0
    );

    if (reply) {
        uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
        size_t size;

        if (open_connection_reply2_encode(reply, buffer, &size) == 0) {
            sendto(server->socket_fd, (const char*)buffer, size, 0,
                   (struct sockaddr*)from, sizeof(*from));
        }

        open_connection_reply2_destroy(reply);
    }
}