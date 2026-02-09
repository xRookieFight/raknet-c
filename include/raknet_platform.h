/*
* This file is a part of raknet-c.
 * All rights reserved.
 */

#ifndef RAKNET_PLATFORM_H
#define RAKNET_PLATFORM_H

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    
    typedef HANDLE pthread_t;
    typedef CRITICAL_SECTION pthread_mutex_t;
    typedef DWORD pthread_attr_t;
    
    #define SHUT_RDWR SD_BOTH
    #define close closesocket
    
    static inline int pthread_create(pthread_t* thread, void* attr, void* (*start_routine)(void*), void* arg) {
        (void)attr;
        *thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)start_routine, arg, 0, NULL);
        return (*thread == NULL) ? -1 : 0;
    }
    
    static inline int pthread_join(pthread_t thread, void** retval) {
        (void)retval;
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        return 0;
    }
    
    static inline int pthread_mutex_init(pthread_mutex_t* mutex, void* attr) {
        (void)attr;
        InitializeCriticalSection(mutex);
        return 0;
    }
    
    static inline int pthread_mutex_destroy(pthread_mutex_t* mutex) {
        DeleteCriticalSection(mutex);
        return 0;
    }
    
    static inline int pthread_mutex_lock(pthread_mutex_t* mutex) {
        EnterCriticalSection(mutex);
        return 0;
    }
    
    static inline int pthread_mutex_unlock(pthread_mutex_t* mutex) {
        LeaveCriticalSection(mutex);
        return 0;
    }
    
    static inline void usleep(unsigned int usec) {
        Sleep(usec / 1000);
    }
    
    static inline int raknet_init_sockets(void) {
        WSADATA wsa;
        return WSAStartup(MAKEWORD(2, 2), &wsa);
    }
    
    static inline void raknet_cleanup_sockets(void) {
        WSACleanup();
    }
    
#else
    #include <pthread.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <unistd.h>
    #include <fcntl.h>
    
    static inline int raknet_init_sockets(void) {
        return 0;
    }
    
    static inline void raknet_cleanup_sockets(void) {
    }
#endif

#endif
