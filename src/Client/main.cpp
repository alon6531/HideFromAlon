//
// Created by User on 27/11/2026.
//

#include "NetClient.h"

#include <iostream>
#include <string>

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    std::cout << std::unitbuf;


    NetClient client;
    if (!client.connect("172.25.107.126", 9500)) {
        return 1;
    }

    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!"); client.send_message("Hello from Alon!");
     client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!"); client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!"); client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
    client.send_message("Hello from Alon!");
     client.send_message("Hello from Alon!");


    // Keep client alive and poll for ~2 seconds so you see the server's reply
    for (int i = 0; i < 120 && client.is_connected(); ++i) {
        client.poll(16);
    }

    while (true) {

    }

    return 0;
}