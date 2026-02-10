#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

OpenConnectionReply1* open_connection_reply1_create(uint64_t server_guid, uint8_t use_encryption, uint16_t mtu_size) {
    OpenConnectionReply1* packet = malloc(sizeof(OpenConnectionReply1));
    if (!packet) return NULL;
    
    packet->packet_id = ID_OPEN_CONNECTION_REPLY_1;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    packet->server_guid = server_guid;
    packet->use_encryption = use_encryption;
    packet->mtu_size = mtu_size;
    
    return packet;
}

void open_connection_reply1_destroy(OpenConnectionReply1* packet) {
    if (packet) {
        free(packet);
    }
}

int open_connection_reply1_encode(OpenConnectionReply1* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    memcpy(buffer + offset, &packet->server_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    buffer[offset++] = packet->use_encryption;
    memcpy(buffer + offset, &packet->mtu_size, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    *size = offset;
    return 0;
}

OpenConnectionReply1* open_connection_reply1_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + RAKNET_MAGIC_SIZE + 8 + 1 + 2) return NULL;
    
    if (buffer[0] != ID_OPEN_CONNECTION_REPLY_1) return NULL;
    
    size_t offset = 1;
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint64_t server_guid;
    memcpy(&server_guid, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    uint8_t use_encryption = buffer[offset++];
    
    uint16_t mtu_size;
    memcpy(&mtu_size, buffer + offset, sizeof(uint16_t));
    
    return open_connection_reply1_create(server_guid, use_encryption, mtu_size);
}