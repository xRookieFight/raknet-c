#include "raknet_packets.h"
#include <stdlib.h>
#include <string.h>

OpenConnectionReply2* open_connection_reply2_create(uint64_t server_guid, uint32_t client_addr, uint16_t client_port, uint16_t mtu_size, uint8_t use_encryption) {
    OpenConnectionReply2* packet = malloc(sizeof(OpenConnectionReply2));
    if (!packet) return NULL;
    
    packet->packet_id = ID_OPEN_CONNECTION_REPLY_2;
    memcpy(packet->magic, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    packet->server_guid = server_guid;
    packet->client_address = client_addr;
    packet->client_port = client_port;
    packet->mtu_size = mtu_size;
    packet->use_encryption = use_encryption;
    
    return packet;
}

void open_connection_reply2_destroy(OpenConnectionReply2* packet) {
    if (packet) {
        free(packet);
    }
}

int open_connection_reply2_encode(OpenConnectionReply2* packet, uint8_t* buffer, size_t* size) {
    if (!packet || !buffer || !size) return -1;
    
    size_t offset = 0;
    
    buffer[offset++] = packet->packet_id;
    memcpy(buffer + offset, packet->magic, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;
    memcpy(buffer + offset, &packet->server_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    memcpy(buffer + offset, &packet->client_address, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, &packet->client_port, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    memcpy(buffer + offset, &packet->mtu_size, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    buffer[offset++] = packet->use_encryption;
    
    *size = offset;
    return 0;
}

OpenConnectionReply2* open_connection_reply2_decode(uint8_t* buffer, size_t size) {
    if (!buffer || size < 1 + RAKNET_MAGIC_SIZE + 8 + 4 + 2 + 2 + 1) return NULL;
    
    if (buffer[0] != ID_OPEN_CONNECTION_REPLY_2) return NULL;
    
    size_t offset = 1;
    
    if (memcmp(buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) return NULL;
    offset += RAKNET_MAGIC_SIZE;
    
    uint64_t server_guid;
    memcpy(&server_guid, buffer + offset, sizeof(uint64_t));
    offset += sizeof(uint64_t);
    
    uint32_t client_addr;
    memcpy(&client_addr, buffer + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    
    uint16_t client_port;
    memcpy(&client_port, buffer + offset, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    uint16_t mtu_size;
    memcpy(&mtu_size, buffer + offset, sizeof(uint16_t));
    offset += sizeof(uint16_t);
    
    uint8_t use_encryption = buffer[offset];
    
    return open_connection_reply2_create(server_guid, client_addr, client_port, mtu_size, use_encryption);
}