/*
* This file is a part of raknet-c.
 * All rights reserved.
 */

#ifndef RAKNET_INTERNAL_H
#define RAKNET_INTERNAL_H

#include "raknet.h"
#include "raknet_platform.h"

#ifdef _WIN32
    #include <winsock2.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
#endif

#define RAKNET_QUEUE_SIZE 256

typedef struct {
    uint8_t data[RAKNET_MAX_PACKET_SIZE];
    size_t size;
    struct sockaddr_in addr;
    uint32_t sequence;
    ReliabilityType reliability;
    uint64_t timestamp;
    int acked;
} QueuedPacket;

typedef struct {
    QueuedPacket packets[RAKNET_QUEUE_SIZE];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
} PacketQueue;

typedef struct {
    struct sockaddr_in addr;
    uint32_t id;
    uint32_t sequence_send;
    uint32_t sequence_recv;
    uint64_t last_recv_time;
    int connected;
} ClientInfo;

struct RakNetServer {
    int socket_fd;
    uint16_t port;
    uint32_t max_clients;
    ClientInfo* clients;
    uint32_t client_count;
    PacketQueue recv_queue;
    PacketQueue send_queue;
    pthread_t thread;
    int running;
    pthread_mutex_t clients_mutex;
    RakNetAdvertisement advertisement;
    int has_advertisement;
    pthread_mutex_t ad_mutex;
};

struct RakNetClient {
    int socket_fd;
    struct sockaddr_in server_addr;
    uint32_t sequence_send;
    uint32_t sequence_recv;
    uint64_t last_recv_time;
    PacketQueue recv_queue;
    PacketQueue send_queue;
    pthread_t thread;
    int connected;
    pthread_mutex_t state_mutex;
};

void queue_init(PacketQueue* queue);
void queue_destroy(PacketQueue* queue);
int queue_push(PacketQueue* queue, const uint8_t* data, size_t size, struct sockaddr_in* addr, ReliabilityType reliability);
int queue_pop(PacketQueue* queue, uint8_t* data, size_t* size, struct sockaddr_in* addr);

#endif