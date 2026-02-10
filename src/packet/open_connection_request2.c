#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

OpenConnectionRequest2* open_connection_request2_create(uint32_t server_addr, uint16_t server_port, uint16_t mtu_size, uint64_t client_guid) {
    OpenConnectionRequest2* packet = malloc(sizeof(OpenConnectionRequest2));
    if (!packet) return NULL;
    
    packet->packet_id = ID_OPEN_CONNECTION_REQUEST_2;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    packet->server_address = server_addr;
    packet->server_port = server_port;
    packet->mtu_size = mtu_size;
    packet->client_guid = client_guid;
    
    return packet;
}

void open_connection_request2_destroy(OpenConnectionRequest2* packet) {
    if (packet) {
        free(packet);
    }
}

int open_connection_request2_encode(OpenConnectionRequest2* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    memcpy(buffer + offset, &packet->server_address, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &packet->server_port, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy(buffer + offset, &packet->mtu_size, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy(buffer + offset, &packet->client_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    *size = offset;
    return 0;
}

OpenConnectionRequest2* open_connection_request2_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + RAKNET_MAGIC_SIZE + 4 + 2 + 2 + 8) return NULL;
    
    if (buffer[0] != ID_OPEN_CONNECTION_REQUEST_2) return NULL;
    
    size_t offset = 1;
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint32_t server_addr;
    memcpy(&server_addr, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    
    uint16_t server_port;
    memcpy(&server_port, buffer + offset, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    uint16_t mtu_size;
    memcpy(&mtu_size, buffer + offset, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    uint64_t client_guid;
    memcpy(&client_guid, buffer + offset, sizeof(uint64_t));
    
    return open_connection_request2_create(server_addr, server_port, mtu_size, client_guid);
}