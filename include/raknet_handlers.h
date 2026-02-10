#ifndef RAKNET_HANDLERS_H
#define RAKNET_HANDLERS_H

#include "raknet_packets.h"

#ifdef _WIN32
    #include <winsock2.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
#endif

typedef struct RakNetServer RakNetServer;

typedef struct {
    void (*on_unconnected_ping)(RakNetServer* server, UnconnectedPing* packet, struct sockaddr_in* from);
    void (*on_open_connection_request1)(RakNetServer* server, OpenConnectionRequest1* packet, struct sockaddr_in* from);
    void (*on_open_connection_request2)(RakNetServer* server, OpenConnectionRequest2* packet, struct sockaddr_in* from);
} PacketHandlers;

void handler_unconnected_ping(RakNetServer* server, UnconnectedPing* packet, struct sockaddr_in* from);
void handler_open_connection_request1(RakNetServer* server, OpenConnectionRequest1* packet, struct sockaddr_in* from);
void handler_open_connection_request2(RakNetServer* server, OpenConnectionRequest2* packet, struct sockaddr_in* from);

#endif