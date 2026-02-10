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
#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#endif

int raknet_client_ping_server(const char* host, uint16_t port, RakNetAdvertisement* ad_out) {
    if (!host || !ad_out) return -1;

    memset(ad_out, 0, sizeof(RakNetAdvertisement));

    if (raknet_init_sockets() != 0) return -1;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        raknet_cleanup_sockets();
        return -1;
    }

#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(host);

    if (server_addr.sin_addr.s_addr == INADDR_NONE) {
        struct addrinfo hints, *result = NULL;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;

        if (getaddrinfo(host, NULL, &hints, &result) == 0) {
            struct sockaddr_in* addr_in = (struct sockaddr_in*)result->ai_addr;
            server_addr.sin_addr = addr_in->sin_addr;
            freeaddrinfo(result);
        } else {
            close(sock);
            raknet_cleanup_sockets();
            return -1;
        }
    }
#else
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);

    struct hostent* server_host = gethostbyname(host);
    if (!server_host) {
        close(sock);
        raknet_cleanup_sockets();
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    memcpy(&server_addr.sin_addr.s_addr, server_host->h_addr, server_host->h_length);
#endif

    uint8_t ping_buffer[1 + 8 + RAKNET_MAGIC_SIZE];
    size_t offset = 0;

    ping_buffer[offset++] = PACKET_TYPE_UNCONNECTED_PING;

    uint64_t current_time = raknet_get_time_ms();
    memcpy(ping_buffer + offset, &current_time, sizeof(uint64_t));
    offset += sizeof(uint64_t);

    memcpy(ping_buffer + offset, RAKNET_MAGIC, RAKNET_MAGIC_SIZE);
    offset += RAKNET_MAGIC_SIZE;

    sendto(sock, (const char*)ping_buffer, offset, 0,
           (struct sockaddr*)&server_addr, sizeof(server_addr));

    uint8_t buffer[RAKNET_MAX_PACKET_SIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    int retries = 20;
    while (retries-- > 0) {
        ssize_t recv_size = recvfrom(sock, (char*)buffer, sizeof(buffer), 0,
                                     (struct sockaddr*)&from_addr, &from_len);

        if (recv_size > 0 && buffer[0] == PACKET_TYPE_UNCONNECTED_PONG) {
            size_t pos = 1;

            if (recv_size < 1 + 8 + 8 + RAKNET_MAGIC_SIZE + 2) {
                continue;
            }

            uint64_t time;
            memcpy(&time, buffer + pos, sizeof(uint64_t));
            pos += sizeof(uint64_t);

            memcpy(&ad_out->server_guid, buffer + pos, sizeof(uint64_t));
            pos += sizeof(uint64_t);

            if (memcmp(buffer + pos, RAKNET_MAGIC, RAKNET_MAGIC_SIZE) != 0) {
                continue;
            }
            pos += RAKNET_MAGIC_SIZE;

            uint16_t string_len_be;
            memcpy(&string_len_be, buffer + pos, sizeof(uint16_t));
            uint16_t string_len = ntohs(string_len_be);
            pos += sizeof(uint16_t);

            if (pos + string_len > (size_t)recv_size) {
                continue;
            }

            char motd_string[1024];
            memcpy(motd_string, buffer + pos, string_len);
            motd_string[string_len] = '\0';

            char* token;
            char* saveptr;
            int field = 0;

            token = strtok_r(motd_string, ";", &saveptr);
            while (token != NULL && field < 12) {
                switch (field) {
                    case 0:
                        break;
                    case 1:
                        strncpy(ad_out->motd_line1, token, sizeof(ad_out->motd_line1) - 1);
                        break;
                    case 2:
                        ad_out->protocol_version = atoi(token);
                        break;
                    case 3:
                        strncpy(ad_out->version_name, token, sizeof(ad_out->version_name) - 1);
                        break;
                    case 4:
                        ad_out->player_count = atoi(token);
                        break;
                    case 5:
                        ad_out->max_players = atoi(token);
                        break;
                    case 6:
                        break;
                    case 7:
                        strncpy(ad_out->motd_line2, token, sizeof(ad_out->motd_line2) - 1);
                        break;
                    case 8:
                        strncpy(ad_out->game_mode, token, sizeof(ad_out->game_mode) - 1);
                        break;
                    case 9:
                        ad_out->game_mode_numeric = atoi(token);
                        break;
                    case 10:
                        ad_out->port_v4 = (uint16_t)atoi(token);
                        break;
                    case 11:
                        ad_out->port_v6 = (uint16_t)atoi(token);
                        break;
                }
                field++;
                token = strtok_r(NULL, ";", &saveptr);
            }

            close(sock);
            raknet_cleanup_sockets();
            return 0;
        }

        usleep(50000);
    }

    close(sock);
    raknet_cleanup_sockets();
    return -1;
}