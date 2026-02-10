#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#endif

UnconnectedPong* unconnected_pong_create(uint64_t time, uint64_t server_guid, const char* server_id) {
    UnconnectedPong* packet = malloc(sizeof(UnconnectedPong));
    if (!packet) return NULL;
    
    packet->packet_id = ID_UNCONNECTED_PONG;
    packet->time = time;
    packet->server_guid = server_guid;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    
    if (server_id) {
        size_t len = strlen(server_id);
        packet->server_id_length = (uint16_t)len;
        packet->server_id_string = (char*)malloc(len + 1);
        if (packet->server_id_string) {
            strcpy(packet->server_id_string, server_id);
        }
    } else {
        packet->server_id_length = 0;
        packet->server_id_string = NULL;
    }
    
    return packet;
}

void unconnected_pong_destroy(UnconnectedPong* packet) {
    if (packet) {
        if (packet->server_id_string) {
            free(packet->server_id_string);
        }
        free(packet);
    }
}

int unconnected_pong_encode(UnconnectedPong* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    
    memcpy(buffer + offset, &packet->time, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    memcpy(buffer + offset, &packet->server_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    
    uint16_t len_be = htons(packet->server_id_length);
    memcpy(buffer + offset, &len_be, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    if (packet->server_id_string && packet->server_id_length > 0) {
        memcpy(buffer + offset, packet->server_id_string, packet->server_id_length);
        offset += packet->server_id_length;
    }
    
    *size = offset;
    return 0;
}

UnconnectedPong* unconnected_pong_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + 8 + 8 + RAKNET_MAGIC_SIZE + 2) return NULL;
    
    if (buffer[0] != ID_UNCONNECTED_PONG) return NULL;
    
    size_t offset = 1;
    
    uint64_t time;
    memcpy(&time, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    uint64_t server_guid;
    memcpy(&server_guid, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint16_t len_be;
    memcpy(&len_be, buffer + offset, sizeof(uint16_t));
    uint16_t str_len = ntohs(len_be);
    offset += sizeof(uint16_t);
    
    if (offset + str_len > size) return NULL;
    
    char* server_id = NULL;
    if (str_len > 0) {
        server_id = (char*)malloc(str_len + 1);
        if (server_id) {
            memcpy(server_id, buffer + offset, str_len);
            server_id[str_len] = '\0';
        }
    }
    
    UnconnectedPong* packet = unconnected_pong_create(time, server_guid, server_id);
    
    if (server_id) {
        free(server_id);
    }
    
    return packet;
}