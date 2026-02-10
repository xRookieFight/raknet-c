#ifndef RAKNET_PACKETS_H
#define RAKNET_PACKETS_H

#include <stdint.h>
#include <stddef.h>

#define RAKNET_MAGIC "\x00\xff\xff\x00\xfe\xfe\xfe\xfe\xfd\xfd\xfd\xfd\x12\x34\x56\x78"
#define RAKNET_MAGIC_SIZE 16

typedef enum {
    ID_UNCONNECTED_PING = 0x01,
    ID_UNCONNECTED_PONG = 0x1c,
    ID_OPEN_CONNECTION_REQUEST_1 = 0x05,
    ID_OPEN_CONNECTION_REPLY_1 = 0x06,
    ID_OPEN_CONNECTION_REQUEST_2 = 0x07,
    ID_OPEN_CONNECTION_REPLY_2 = 0x08,
    ID_CONNECTION_REQUEST = 0x09,
    ID_CONNECTION_REQUEST_ACCEPTED = 0x10,
    ID_NEW_INCOMING_CONNECTION = 0x13,
    ID_DISCONNECT_NOTIFICATION = 0x15,
    ID_USER_PACKET_ENUM = 0x80
} RakNetPacketID;

typedef struct {
    uint8_t packet_id;
    uint64_t time;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    uint64_t client_guid;
} UnconnectedPing;

typedef struct {
    uint8_t packet_id;
    uint64_t time;
    uint64_t server_guid;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    char* server_id_string;
    uint16_t server_id_length;
} UnconnectedPong;

typedef struct {
    uint8_t packet_id;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    uint8_t protocol_version;
    uint16_t mtu_size;
} OpenConnectionRequest1;

typedef struct {
    uint8_t packet_id;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    uint64_t server_guid;
    uint8_t use_encryption;
    uint16_t mtu_size;
} OpenConnectionReply1;

typedef struct {
    uint8_t packet_id;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    uint32_t server_address;
    uint16_t server_port;
    uint16_t mtu_size;
    uint64_t client_guid;
} OpenConnectionRequest2;

typedef struct {
    uint8_t packet_id;
    uint8_t magic[RAKNET_MAGIC_SIZE];
    uint64_t server_guid;
    uint32_t client_address;
    uint16_t client_port;
    uint16_t mtu_size;
    uint8_t use_encryption;
} OpenConnectionReply2;

UnconnectedPing* unconnected_ping_create(uint64_t time, uint64_t client_guid);
void unconnected_ping_destroy(UnconnectedPing* packet);
int unconnected_ping_encode(UnconnectedPing* packet, uint8_t* buffer, size_t* size);
UnconnectedPing* unconnected_ping_decode(uint8_t* buffer, size_t size);

UnconnectedPong* unconnected_pong_create(uint64_t time, uint64_t server_guid, const char* server_id);
void unconnected_pong_destroy(UnconnectedPong* packet);
int unconnected_pong_encode(UnconnectedPong* packet, uint8_t* buffer, size_t* size);
UnconnectedPong* unconnected_pong_decode(uint8_t* buffer, size_t size);

OpenConnectionRequest1* open_connection_request1_create(uint8_t protocol_version, uint16_t mtu_size);
void open_connection_request1_destroy(OpenConnectionRequest1* packet);
int open_connection_request1_encode(OpenConnectionRequest1* packet, uint8_t* buffer, size_t* size);
OpenConnectionRequest1* open_connection_request1_decode(uint8_t* buffer, size_t size);

OpenConnectionReply1* open_connection_reply1_create(uint64_t server_guid, uint8_t use_encryption, uint16_t mtu_size);
void open_connection_reply1_destroy(OpenConnectionReply1* packet);
int open_connection_reply1_encode(OpenConnectionReply1* packet, uint8_t* buffer, size_t* size);
OpenConnectionReply1* open_connection_reply1_decode(uint8_t* buffer, size_t size);

OpenConnectionRequest2* open_connection_request2_create(uint32_t server_addr, uint16_t server_port, uint16_t mtu_size, uint64_t client_guid);
void open_connection_request2_destroy(OpenConnectionRequest2* packet);
int open_connection_request2_encode(OpenConnectionRequest2* packet, uint8_t* buffer, size_t* size);
OpenConnectionRequest2* open_connection_request2_decode(uint8_t* buffer, size_t size);

OpenConnectionReply2* open_connection_reply2_create(uint64_t server_guid, uint32_t client_addr, uint16_t client_port, uint16_t mtu_size, uint8_t use_encryption);
void open_connection_reply2_destroy(OpenConnectionReply2* packet);
int open_connection_reply2_encode(OpenConnectionReply2* packet, uint8_t* buffer, size_t* size);
OpenConnectionReply2* open_connection_reply2_decode(uint8_t* buffer, size_t size);

#endif