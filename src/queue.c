/*
* This file is a part of raknet-c. (2026)
* All rights reserved. (c)
*/

#include "raknet_internal.h"
#include <string.h>
#include <stdlib.h>

void queue_init(PacketQueue* queue) {
    memset(queue, 0, sizeof(PacketQueue));
    pthread_mutex_init(&queue->mutex, NULL);
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
}

void queue_destroy(PacketQueue* queue) {
    pthread_mutex_destroy(&queue->mutex);
}

int queue_push(PacketQueue* queue, const uint8_t* data, size_t size, struct sockaddr_in* addr, ReliabilityType reliability) {
    pthread_mutex_lock(&queue->mutex);
    
    if (queue->count >= RAKNET_QUEUE_SIZE) {
        pthread_mutex_unlock(&queue->mutex);
        return -1;
    }
    
    QueuedPacket* packet = &queue->packets[queue->tail];
    memcpy(packet->data, data, size);
    packet->size = size;
    if (addr) {
        packet->addr = *addr;
    }
    packet->reliability = reliability;
    packet->timestamp = raknet_get_time_ms();
    packet->acked = 0;
    
    queue->tail = (queue->tail + 1) % RAKNET_QUEUE_SIZE;
    queue->count++;
    
    pthread_mutex_unlock(&queue->mutex);
    return 0;
}

int queue_pop(PacketQueue* queue, uint8_t* data, size_t* size, struct sockaddr_in* addr) {
    pthread_mutex_lock(&queue->mutex);
    
    if (queue->count == 0) {
        pthread_mutex_unlock(&queue->mutex);
        return -1;
    }
    
    QueuedPacket* packet = &queue->packets[queue->head];
    memcpy(data, packet->data, packet->size);
    *size = packet->size;
    if (addr) {
        *addr = packet->addr;
    }
    
    queue->head = (queue->head + 1) % RAKNET_QUEUE_SIZE;
    queue->count--;
    
    pthread_mutex_unlock(&queue->mutex);
    return 0;
}
