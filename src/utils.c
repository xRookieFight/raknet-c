/*
* This file is a part of raknet-c. (2026)
* All rights reserved. (c)
*/

#include "raknet.h"
#include <stdlib.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/time.h>
#endif

uint64_t raknet_get_time_ms() {
#ifdef _WIN32
    return GetTickCount64();
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (uint64_t)(tv.tv_usec) / 1000;
#endif
}

void raknet_packet_destroy(RakNetPacket* packet) {
    if (packet) {
        if (packet->data) {
            free(packet->data);
        }
        free(packet);
    }
}
