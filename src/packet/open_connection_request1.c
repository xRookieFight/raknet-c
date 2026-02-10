#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

OpenConnectionRequest1* open_connection_request1_create(uint8_t protocol_version, uint16_t mtu_size) {
    OpenConnectionRequest1* packet = malloc(sizeof(OpenConnectionRequest1));
    if (!packet) return NULL;
    
    packet->packet_id = ID_OPEN_CONNECTION_REQUEST_1;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    packet->protocol_version = protocol_version;
    packet->mtu_size = mtu_size;
    
    return packet;
}

void open_connection_request1_destroy(OpenConnectionRequest1* packet) {
    if (packet) {
        free(packet);
    }
}

int open_connection_request1_encode(OpenConnectionRequest1* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    buffer[offset++] = packet->protocol_version;
    
    size_t padding = packet->mtu_size - offset;
    if (padding > 0) {
        memset(buffer + offset, 0, padding);
        offset += padding;
    }
    
    *size = offset;
    return 0;
}

OpenConnectionRequest1* open_connection_request1_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + RAKNET_MAGIC_SIZE + 1) return NULL;
    
    if (buffer[0] != ID_OPEN_CONNECTION_REQUEST_1) return NULL;
    
    size_t offset = 1;
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint8_t protocol_version = buffer[offset++];
    uint16_t mtu_size = (uint16_t)size;
    
    return open_connection_request1_create(protocol_version, mtu_size);
}