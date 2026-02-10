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
#include "raknet_packets.h"
#include "raknet_handlers.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#endif

static void* server_thread(void* arg);

RakNetServer* raknet_server_create(uint16_t port, uint32_t max_clients) {
    RakNetServer* server = (RakNetServer*)malloc(sizeof(RakNetServer));
    if (!server) return NULL;

    memset(server, 0, sizeof(RakNetServer));
    server->port = port;
    server->max_clients = max_clients;
    server->socket_fd = -1;
    server->running = 0;
    server->has_advertisement = 0;

    server->clients = (ClientInfo*)calloc(max_clients, sizeof(ClientInfo));
    if (!server->clients) {
        free(server);
        return NULL;
    }

    queue_init(&server->recv_queue);
    queue_init(&server->send_queue);
    pthread_mutex_init(&server->clients_mutex, NULL);
    pthread_mutex_init(&server->ad_mutex, NULL);

    return server;
}

int raknet_server_start(RakNetServer* server) {
    if (!server || server->running) return -1;

    if (raknet_init_sockets() != 0) return -1;

    server->socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (server->socket_fd < 0) {
        raknet_cleanup_sockets();
        return -1;
    }

#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(server->socket_fd, FIONBIO, &mode);
#else
    int flags = fcntl(server->socket_fd, F_GETFL, 0);
    fcntl(server->socket_fd, F_SETFL, flags | O_NONBLOCK);
#endif

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(server->port);

    if (bind(server->socket_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(server->socket_fd);
        raknet_cleanup_sockets();
        return -1;
    }

    server->running = 1;
    if (pthread_create(&server->thread, NULL, server_thread, server) != 0) {
        server->running = 0;
        close(server->socket_fd);
        raknet_cleanup_sockets();
        return -1;
    }

    return 0;
}

void raknet_server_stop(RakNetServer* server) {
    if (!server || !server->running) return;

    server->running = 0;
    pthread_join(server->thread, NULL);

    if (server->socket_fd >= 0) {
        close(server->socket_fd);
        server->socket_fd = -1;
    }

    raknet_cleanup_sockets();
}

void raknet_server_destroy(RakNetServer* server) {
    if (!server) return;

    raknet_server_stop(server);

    queue_destroy(&server->recv_queue);
    queue_destroy(&server->send_queue);
    pthread_mutex_destroy(&server->clients_mutex);
    pthread_mutex_destroy(&server->ad_mutex);

    if (server->clients) {
        free(server->clients);
    }

    free(server);
}

static ClientInfo* find_client_by_addr(RakNetServer* server, struct sockaddr_in* addr) {
    for (uint32_t i = 0; i < server->max_clients; i++) {
        ClientInfo* client = &server->clients[i];
        if (client->connected &&
            client->addr.sin_addr.s_addr == addr->sin_addr.s_addr &&
            client->addr.sin_port == addr->sin_port) {
            return client;
        }
    }
    return NULL;
}

static ClientInfo* allocate_client(RakNetServer* server, struct sockaddr_in* addr) {
    for (uint32_t i = 0; i < server->max_clients; i++) {
        ClientInfo* client = &server->clients[i];
        if (!client->connected) {
            client->addr = *addr;
            client->id = i;
            client->sequence_send = 0;
            client->sequence_recv = 0;
            client->last_recv_time = raknet_get_time_ms();
            client->connected = 1;
            server->client_count++;
            return client;
        }
    }
    return NULL;
}

static void* server_thread(void* arg) {
    RakNetServer* server = (RakNetServer*)arg;
    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    while (server->running) {
        ssize_t recv_size = recvfrom(server->socket_fd, (char*)buffer, sizeof(buffer), 0,
                                     (struct sockaddr*)&client_addr, &addr_len);
        if (recv_size > 0) {
            uint8_t packet_id = buffer[0];

            switch (packet_id) {
                case ID_UNCONNECTED_PING: {
                    UnconnectedPing* ping = unconnected_ping_decode(buffer, recv_size);
                    if (ping) {
                        handler_unconnected_ping(server, ping, &client_addr);
                        unconnected_ping_destroy(ping);
                    }
                    break;
                }
                case ID_OPEN_CONNECTION_REQUEST_1: {
                    OpenConnectionRequest1* req = open_connection_request1_decode(buffer, recv_size);
                    if (req) {
                        handler_open_connection_request1(server, req, &client_addr);
                        open_connection_request1_destroy(req);
                    }
                    break;
                }
                case ID_OPEN_CONNECTION_REQUEST_2: {
                    OpenConnectionRequest2* req = open_connection_request2_decode(buffer, recv_size);
                    if (req) {
                        handler_open_connection_request2(server, req, &client_addr);
                        open_connection_request2_destroy(req);
                    }
                    break;
                }
                default:
                    break;
            }
        }

        usleep(1000);
    }

    return NULL;
}

void raknet_server_set_advertisement(RakNetServer* server, const RakNetAdvertisement* ad) {
    if (!server || !ad) return;

    pthread_mutex_lock(&server->ad_mutex);
    server->advertisement = *ad;
    server->has_advertisement = 1;
    pthread_mutex_unlock(&server->ad_mutex);
}

int raknet_server_send(RakNetServer* server, uint32_t client_id, const void* data, size_t size, ReliabilityType reliability) {
    (void)reliability;
    if (!server || !server->running || client_id >= server->max_clients) return -1;

    pthread_mutex_lock(&server->clients_mutex);
    ClientInfo* client = &server->clients[client_id];

    if (!client->connected) {
        pthread_mutex_unlock(&server->clients_mutex);
        return -1;
    }

    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    buffer[0] = PACKET_TYPE_USER_DATA;
    memcpy(buffer + 1, data, size);

    ssize_t sent = sendto(server->socket_fd, (const char*)buffer, size + 1, 0,
                          (struct sockaddr*)&client->addr, sizeof(client->addr));

    pthread_mutex_unlock(&server->clients_mutex);

    return (sent > 0) ? 0 : -1;
}

RakNetPacket* raknet_server_receive(RakNetServer* server) {
    if (!server) return NULL;

    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    size_t size;
    struct sockaddr_in addr;

    if (queue_pop(&server->recv_queue, buffer, &size, &addr) < 0) {
        return NULL;
    }

    pthread_mutex_lock(&server->clients_mutex);
    ClientInfo* client = find_client_by_addr(server, &addr);
    pthread_mutex_unlock(&server->clients_mutex);

    if (!client) return NULL;

    RakNetPacket* packet = (RakNetPacket*)malloc(sizeof(RakNetPacket));
    if (!packet) return NULL;

    packet->data = (uint8_t*)malloc(size - 1);
    if (!packet->data) {
        free(packet);
        return NULL;
    }

    memcpy(packet->data, buffer + 1, size - 1);
    packet->size = size - 1;
    packet->client_id = client->id;
    packet->type = PACKET_TYPE_USER_DATA;
    packet->timestamp = raknet_get_time_ms();

    return packet;
}

int raknet_server_is_running(RakNetServer* server) {
    return server ? server->running : 0;
}

uint32_t raknet_server_get_client_count(RakNetServer* server) {
    if (!server) return 0;

    pthread_mutex_lock(&server->clients_mutex);
    uint32_t count = server->client_count;
    pthread_mutex_unlock(&server->clients_mutex);

    return count;
}