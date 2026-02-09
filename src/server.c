/*
* This file is a part of raknet-c. (2026)
* All rights reserved. (c)
*/

#include "raknet_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#endif

static void* server_thread(void* arg);
static void handle_unconnected_ping(RakNetServer* server, struct sockaddr_in* from_addr, uint8_t* buffer, size_t recv_size);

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
            PacketType type = buffer[0];

            if (type == PACKET_TYPE_UNCONNECTED_PING) {
                handle_unconnected_ping(server, &client_addr, buffer, recv_size);
                continue;
            }

            pthread_mutex_lock(&server->clients_mutex);

            ClientInfo* client = find_client_by_addr(server, &client_addr);

            if (type == PACKET_TYPE_CONNECT_REQUEST && !client) {
                client = allocate_client(server, &client_addr);
                if (client) {
                    uint8_t response[2] = {PACKET_TYPE_CONNECT_RESPONSE, 1};
                    sendto(server->socket_fd, (const char*)response, 2, 0,
                           (struct sockaddr*)&client_addr, addr_len);
                }
            } else if (client) {
                client->last_recv_time = raknet_get_time_ms();

                if (type == PACKET_TYPE_DISCONNECT) {
                    client->connected = 0;
                    server->client_count--;
                } else if (type == PACKET_TYPE_USER_DATA) {
                    queue_push(&server->recv_queue, buffer, recv_size, &client_addr, RELIABILITY_RELIABLE);
                }
            }

            pthread_mutex_unlock(&server->clients_mutex);
        }

        pthread_mutex_lock(&server->clients_mutex);
        uint64_t current_time = raknet_get_time_ms();
        for (uint32_t i = 0; i < server->max_clients; i++) {
            ClientInfo* client = &server->clients[i];
            if (client->connected &&
                (current_time - client->last_recv_time) > RAKNET_DEFAULT_TIMEOUT) {
                client->connected = 0;
                server->client_count--;
            }
        }
        pthread_mutex_unlock(&server->clients_mutex);

        usleep(1000);
    }

    return NULL;
}

static void handle_unconnected_ping(RakNetServer* server, struct sockaddr_in* from_addr, uint8_t* buffer, size_t recv_size) {
    pthread_mutex_lock(&server->ad_mutex);

    if (!server->has_advertisement) {
        pthread_mutex_unlock(&server->ad_mutex);
        return;
    }

    if (recv_size < 1 + 8 + RAKNET_MAGIC_SIZE) {
        pthread_mutex_unlock(&server->ad_mutex);
        return;
    }

    if (memcmp(buffer + 1 + 8, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) {
        pthread_mutex_unlock(&server->ad_mutex);
        return;
    }

    uint8_t response[RAKNET_MAX_PACKET_SIZE];
    size_t offset = 0;

    response[offset++] = PACKET_TYPE_UNCONNECTED_PONG;

    uint64_t client_time;
    memcpy(&client_time, buffer + 1, sizeof(uint64_t));
    memcpy(response + offset, &client_time, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    memcpy(response + offset, &server->advertisement.server_guid, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    memcpy(response + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;

    char motd_string[1024];
    snprintf(motd_string, sizeof(motd_string),
             "MCPE;%s;%d;%s;%d;%d;%llu;%s;%s;%d;%u;%u;",
             server->advertisement.motd_line1,
             server->advertisement.protocol_version,
             server->advertisement.version_name,
             server->client_count,
             server->advertisement.max_players,
             (unsigned long long)server->advertisement.server_guid,
             server->advertisement.motd_line2,
             server->advertisement.game_mode,
             server->advertisement.game_mode_numeric,
             (unsigned int)server->advertisement.port_v4,
             (unsigned int)server->advertisement.port_v6);

    uint16_t string_len = (uint16_t)strlen(motd_string);
    uint16_t string_len_be = htons(string_len);
    memcpy(response + offset, &string_len_be, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    memcpy(response + offset, motd_string, string_len);
    offset += string_len;

    sendto(server->socket_fd, (const char*)response, offset, 0,
           (struct sockaddr*)from_addr, sizeof(*from_addr));

    pthread_mutex_unlock(&server->ad_mutex);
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