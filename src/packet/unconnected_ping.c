#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

UnconnectedPing* unconnected_ping_create(const uint64_t time, const uint64_t client_guid) {
    UnconnectedPing* packet = malloc(sizeof(UnconnectedPing));
    if (!packet) return NULL;
    
    packet->packet_id = ID_UNCONNECTED_PING;
    packet->time = time;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    packet->client_guid = client_guid;
    
    return packet;
}

void unconnected_ping_destroy(UnconnectedPing* packet) {
    if (packet) {
        free(packet);
    }
}

int unconnected_ping_encode(UnconnectedPing* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    memcpy(buffer + offset, &packet->time, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    memcpy(buffer + offset, &packet->client_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    *size = offset;
    return 0;
}

UnconnectedPing* unconnected_ping_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + 8 + RAKNET_MAGIC_SIZE + 8) return NULL;
    
    if (buffer[0] != ID_UNCONNECTED_PING) return NULL;
    
    size_t offset = 1;
    
    uint64_t time;
    memcpy(&time, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint64_t client_guid;
    memcpy(&client_guid, buffer + offset, sizeof(uint64_t));
    
    return unconnected_ping_create(time, client_guid);
}