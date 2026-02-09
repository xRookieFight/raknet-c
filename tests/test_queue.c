#include "raknet_internal.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

int main() {
    printf("Running queue tests...\n");
    
    PacketQueue queue;
    queue_init(&queue);
    
    uint8_t test_data[] = "Test packet data";
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    
    int result = queue_push(&queue, test_data, sizeof(test_data), &addr, RELIABILITY_RELIABLE);
    assert(result == 0);
    assert(queue.count == 1);
    
    uint8_t recv_data[1024];
    size_t recv_size;
    struct sockaddr_in recv_addr;
    
    result = queue_pop(&queue, recv_data, &recv_size, &recv_addr);
    assert(result == 0);
    assert(recv_size == sizeof(test_data));
    assert(memcmp(recv_data, test_data, recv_size) == 0);
    assert(queue.count == 0);
    
    result = queue_pop(&queue, recv_data, &recv_size, &recv_addr);
    assert(result == -1);
    
    for (int i = 0; i < RAKNET_QUEUE_SIZE; i++) {
        result = queue_push(&queue, test_data, sizeof(test_data), &addr, RELIABILITY_RELIABLE);
        assert(result == 0);
    }
    assert(queue.count == RAKNET_QUEUE_SIZE);
    
    result = queue_push(&queue, test_data, sizeof(test_data), &addr, RELIABILITY_RELIABLE);
    assert(result == -1);
    
    queue_destroy(&queue);
    
    printf("All queue tests passed!\n");
    return 0;
}
