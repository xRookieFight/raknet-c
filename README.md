# raknet-c

Cross-platform RakNet implementation written in C

<a href="https://github.com/xRookieFight/raknet-c/actions/workflows/main.yml">
<img src="https://github.com/xRookieFight/raknet-c/actions/workflows/main.yml/badge.svg" alt="CI" />
</a>

<a href="https://www.gnu.org/licenses/lgpl-3.0.html" target="_blank">
<img alt="License: LGPL-3" src="https://img.shields.io/badge/License-LGPL--3-yellow.svg" />
</a>

## Building

### Prerequisites

- GCC or Clang compiler
- Make
- pthread library (POSIX systems)

## Usage

### Server Example

```c
#include "raknet.h"

RakNetServer* server = raknet_server_create(19132, 10);
raknet_server_start(server);

while (running) {
    RakNetPacket* packet = raknet_server_receive(server);
    if (packet) {
        raknet_server_send(server, packet->client_id, data, size, RELIABILITY_RELIABLE);
        raknet_packet_destroy(packet);
    }
}

raknet_server_destroy(server);
```

### Client Example

```c
#include "raknet.h"

RakNetClient* client = raknet_client_create();
raknet_client_connect(client, "127.0.0.1", 19132);

while (connected) {
    RakNetPacket* packet = raknet_client_receive(client);
    if (packet) {
        raknet_packet_destroy(packet);
    }
}

raknet_client_destroy(client);
```

## License

[LGPL-3 License](./LICENSE)

## Contributing

Pull requests are welcome. For major changes, please open an issue first to discuss what you would like to change.
