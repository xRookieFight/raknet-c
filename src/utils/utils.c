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
