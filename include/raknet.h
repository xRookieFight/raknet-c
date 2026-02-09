/*
* This file is a part of raknet-c.
 * All rights reserved.
 */

#ifndef RAKNET_H
#define RAKNET_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RAKNET_VERSION "1.0.0"
#define RAKNET_MAX_PACKET_SIZE 1400
#define RAKNET_DEFAULT_TIMEOUT 10000
#define RAKNET_MAGIC "\x00\xff\xff\x00\xfe\xfe\xfe\xfe\xfd\xfd\xfd\xfd\x12\x34\x56\x78"
#define RAKNET_MAGIC_SIZE 16

typedef enum {
    RELIABILITY_UNRELIABLE,
    RELIABILITY_UNRELIABLE_SEQUENCED,
    RELIABILITY_RELIABLE,
    RELIABILITY_RELIABLE_ORDERED
} ReliabilityType;

typedef enum {
    PACKET_TYPE_USER_DATA = 0,
    PACKET_TYPE_CONNECT_REQUEST,
    PACKET_TYPE_CONNECT_RESPONSE,
    PACKET_TYPE_DISCONNECT,
    PACKET_TYPE_PING,
    PACKET_TYPE_PONG,
    PACKET_TYPE_ACK,
    PACKET_TYPE_UNCONNECTED_PING = 0x01,
    PACKET_TYPE_UNCONNECTED_PONG = 0x1c
} PacketType;

typedef struct {
    uint8_t* data;
    size_t size;
    uint32_t client_id;
    PacketType type;
    uint64_t timestamp;
} RakNetPacket;

typedef struct {
    char motd_line1[256];
    char motd_line2[256];
    int32_t protocol_version;
    char version_name[64];
    int32_t player_count;
    int32_t max_players;
    uint64_t server_guid;
    char game_mode[64];
    int32_t game_mode_numeric;
    uint16_t port_v4;
    uint16_t port_v6;
} RakNetAdvertisement;

typedef struct RakNetServer RakNetServer;
typedef struct RakNetClient RakNetClient;

RakNetServer* raknet_server_create(uint16_t port, uint32_t max_clients);
int raknet_server_start(RakNetServer* server);
void raknet_server_stop(RakNetServer* server);
void raknet_server_destroy(RakNetServer* server);
int raknet_server_send(RakNetServer* server, uint32_t client_id, const void* data, size_t size, ReliabilityType reliability);
RakNetPacket* raknet_server_receive(RakNetServer* server);
int raknet_server_is_running(RakNetServer* server);
uint32_t raknet_server_get_client_count(RakNetServer* server);
void raknet_server_set_advertisement(RakNetServer* server, const RakNetAdvertisement* ad);

RakNetClient* raknet_client_create();
int raknet_client_connect(RakNetClient* client, const char* host, uint16_t port);
void raknet_client_disconnect(RakNetClient* client);
void raknet_client_destroy(RakNetClient* client);
int raknet_client_send(RakNetClient* client, const void* data, size_t size, ReliabilityType reliability);
RakNetPacket* raknet_client_receive(RakNetClient* client);
int raknet_client_is_connected(RakNetClient* client);
int raknet_client_ping_server(const char* host, uint16_t port, RakNetAdvertisement* ad_out);

void raknet_packet_destroy(RakNetPacket* packet);

uint64_t raknet_get_time_ms();

#ifdef __cplusplus
}
#endif

#endif