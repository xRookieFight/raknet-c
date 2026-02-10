/*
* This file is a part of raknet-c.
* All rights reserved. (c) 2026
*
* raknet-c is not affiliated with Jenkins Software LLC nor RakNet.
*
* It is free software: you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation, either version 3 of the License, or
* (at your option) any later version.
*/

#include "raknet_internal.h"
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#endif

static void* client_thread(void* arg);

RakNetClient* raknet_client_create() {
    RakNetClient* client = (RakNetClient*)malloc(sizeof(RakNetClient));
    if (!client) return NULL;
    
    memset(client, 0, sizeof(RakNetClient));
    client->socket_fd = -1;
    client->connected = 0;
    client->sequence_send = 0;
    client->sequence_recv = 0;
    
    queue_init(&client->recv_queue);
    queue_init(&client->send_queue);
    pthread_mutex_init(&client->state_mutex, NULL);
    
    return client;
}

int raknet_client_connect(RakNetClient* client, const char* host, uint16_t port) {
    if (!client || client->connected) return -1;
    
    if (raknet_init_sockets() != 0) return -1;
    
    client->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (client->socket_fd < 0) {
        raknet_cleanup_sockets();
        return -1;
    }
    
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(client->socket_fd, FIONBIO, &mode);
    
    memset(&client->server_addr, 0, sizeof(client->server_addr));
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(port);
    client->server_addr.sin_addr.s_addr = inet_addr(host);
    
    if (client->server_addr.sin_addr.s_addr == INADDR_NONE) {
        struct addrinfo hints, *result = NULL;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        
        if (getaddrinfo(host, NULL, &hints, &result) == 0) {
            struct sockaddr_in* addr_in = (struct sockaddr_in*)result->ai_addr;
            client->server_addr.sin_addr = addr_in->sin_addr;
            freeaddrinfo(result);
        } else {
            close(client->socket_fd);
            raknet_cleanup_sockets();
            return -1;
        }
    }
#else
    int flags = fcntl(client->socket_fd, F_GETFL, 0);
    fcntl(client->socket_fd, F_SETFL, flags | O_NONBLOCK);
    
    struct hostent* server_host = gethostbyname(host);
    if (!server_host) {
        close(client->socket_fd);
        raknet_cleanup_sockets();
        return -1;
    }
    
    memset(&client->server_addr, 0, sizeof(client->server_addr));
    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(port);
    memcpy(&client->server_addr.sin_addr.s_addr, server_host->h_addr, server_host->h_length);
#endif
    
    uint8_t connect_msg[1] = {PACKET_TYPE_CONNECT_REQUEST};
    sendto(client->socket_fd, (const char*)connect_msg, 1, 0,
           (struct sockaddr*)&client->server_addr, sizeof(client->server_addr));
    
    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);
    
    int retries = 50;
    while (retries-- > 0) {
        ssize_t recv_size = recvfrom(client->socket_fd, (char*)buffer, sizeof(buffer), 0,
                                     (struct sockaddr*)&from_addr, &from_len);
        
        if (recv_size > 0 && buffer[0] == PACKET_TYPE_CONNECT_RESPONSE) {
            pthread_mutex_lock(&client->state_mutex);
            client->connected = 1;
            client->last_recv_time = raknet_get_time_ms();
            pthread_mutex_unlock(&client->state_mutex);
            
            if (pthread_create(&client->thread, NULL, client_thread, client) != 0) {
                client->connected = 0;
                close(client->socket_fd);
                raknet_cleanup_sockets();
                return -1;
            }
            
            return 0;
        }
        
        usleep(100000);
    }
    
    close(client->socket_fd);
    raknet_cleanup_sockets();
    return -1;
}

void raknet_client_disconnect(RakNetClient* client) {
    if (!client) return;
    
    pthread_mutex_lock(&client->state_mutex);
    if (client->connected) {
        uint8_t disconnect_msg[1] = {PACKET_TYPE_DISCONNECT};
        sendto(client->socket_fd, (const char*)disconnect_msg, 1, 0,
               (struct sockaddr*)&client->server_addr, sizeof(client->server_addr));
        
        client->connected = 0;
    }
    pthread_mutex_unlock(&client->state_mutex);
    
    if (client->socket_fd >= 0) {
        pthread_join(client->thread, NULL);
        close(client->socket_fd);
        client->socket_fd = -1;
    }
    
    raknet_cleanup_sockets();
}

void raknet_client_destroy(RakNetClient* client) {
    if (!client) return;
    
    raknet_client_disconnect(client);
    
    queue_destroy(&client->recv_queue);
    queue_destroy(&client->send_queue);
    pthread_mutex_destroy(&client->state_mutex);
    
    free(client);
}

static void* client_thread(void* arg) {
    RakNetClient* client = (RakNetClient*)arg;
    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);
    
    while (1) {
        pthread_mutex_lock(&client->state_mutex);
        int is_connected = client->connected;
        pthread_mutex_unlock(&client->state_mutex);
        
        if (!is_connected) break;
        
        ssize_t recv_size = recvfrom(client->socket_fd, (char*)buffer, sizeof(buffer), 0,
                                     (struct sockaddr*)&from_addr, &from_len);
        
        if (recv_size > 0) {
            pthread_mutex_lock(&client->state_mutex);
            client->last_recv_time = raknet_get_time_ms();
            
            PacketType type = buffer[0];
            if (type == PACKET_TYPE_USER_DATA) {
                queue_push(&client->recv_queue, buffer, recv_size, &from_addr, RELIABILITY_RELIABLE);
            } else if (type == PACKET_TYPE_DISCONNECT) {
                client->connected = 0;
            }
            pthread_mutex_unlock(&client->state_mutex);
        }
        
        pthread_mutex_lock(&client->state_mutex);
        uint64_t current_time = raknet_get_time_ms();
        if ((current_time - client->last_recv_time) > RAKNET_DEFAULT_TIMEOUT) {
            client->connected = 0;
        }
        pthread_mutex_unlock(&client->state_mutex);
        
        usleep(1000);
    }
    
    return NULL;
}

int raknet_client_send(RakNetClient* client, const void* data, size_t size, ReliabilityType reliability) {
    (void)reliability;
    if (!client) return -1;
    
    pthread_mutex_lock(&client->state_mutex);
    if (!client->connected) {
        pthread_mutex_unlock(&client->state_mutex);
        return -1;
    }
    
    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    buffer[0] = PACKET_TYPE_USER_DATA;
    memcpy(buffer + 1, data, size);
    
    ssize_t sent = sendto(client->socket_fd, (const char*)buffer, size + 1, 0,
                          (struct sockaddr*)&client->server_addr, sizeof(client->server_addr));
    
    pthread_mutex_unlock(&client->state_mutex);
    
    return (sent > 0) ? 0 : -1;
}

RakNetPacket* raknet_client_receive(RakNetClient* client) {
    if (!client) return NULL;
    
    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    size_t size;
    struct sockaddr_in addr;
    
    if (queue_pop(&client->recv_queue, buffer, &size, &addr) < 0) {
        return NULL;
    }
    
    RakNetPacket* packet = (RakNetPacket*)malloc(sizeof(RakNetPacket));
    if (!packet) return NULL;
    
    packet->data = (uint8_t*)malloc(size - 1);
    if (!packet->data) {
        free(packet);
        return NULL;
    }
    
    memcpy(packet->data, buffer + 1, size - 1);
    packet->size = size - 1;
    packet->client_id = 0;
    packet->type = PACKET_TYPE_USER_DATA;
    packet->timestamp = raknet_get_time_ms();
    
    return packet;
}

int raknet_client_is_connected(RakNetClient* client) {
    if (!client) return 0;
    
    pthread_mutex_lock(&client->state_mutex);
    int connected = client->connected;
    pthread_mutex_unlock(&client->state_mutex);
    
    return connected;
}
