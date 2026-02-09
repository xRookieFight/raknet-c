#include "raknet.h"
#include <stdio.h>
#include <assert.h>
#include <unistd.h>

int main() {
    printf("Running connection tests...\n");
    
    RakNetServer* server = raknet_server_create(7778, 5);
    assert(server != NULL);
    
    int result = raknet_server_start(server);
    assert(result == 0);
    assert(raknet_server_is_running(server));
    
    usleep(100000);
    
    RakNetClient* client = raknet_client_create();
    assert(client != NULL);
    
    result = raknet_client_connect(client, "127.0.0.1", 7778);
    assert(result == 0);
    assert(raknet_client_is_connected(client));
    
    usleep(100000);
    
    assert(raknet_server_get_client_count(server) == 1);
    
    const char* test_msg = "Hello Server";
    result = raknet_client_send(client, test_msg, strlen(test_msg), RELIABILITY_RELIABLE);
    assert(result == 0);
    
    usleep(100000);
    
    RakNetPacket* packet = raknet_server_receive(server);
    if (packet) {
        assert(packet->size == strlen(test_msg));
        assert(memcmp(packet->data, test_msg, packet->size) == 0);
        raknet_packet_destroy(packet);
    }
    
    raknet_client_disconnect(client);
    raknet_client_destroy(client);
    
    usleep(100000);
    
    raknet_server_stop(server);
    raknet_server_destroy(server);
    
    printf("All connection tests passed!\n");
    return 0;
}
